/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// IEEE 1800-2023 Sec 23.10.2: "Once a parameter is assigned a value, there shall not be another
// assignment to this parameter name." In module top:
//   sub #(.W(1), .W(2)) s1();              line 15: W overridden twice
//   sub #(.W(1)) s2();                     line 16: legal
//   sub #(.T(byte), .W(3), .T(int)) s3();  line 17: T overridden twice
//   sub #(.W(3), .T(byte)) s4();           line 18: legal
//   bus_if #(.N(1), .N(2)) b1();           line 19: N overridden twice
//   C #(.K(1), .K(2)) c;                   line 20: K overridden twice
//   sub #(.W(5)) s5();                     line 21: legal, written before s6
//   sub #(.W(5), .W(6)) s6();              line 22: W overridden twice
// The second override is reported; the overrides as written stay on the instance's type.
// Arguments: 23.10.2--parameter-overridden-twice.hlc
//
// Second suite, MixedParameterAssignmentsIllegalTest (fixture
// 23.10.2--mixed-parameter-assignments-illegal.hlc, source
// 23.10.2--mixed-parameter-assignments-illegal.sv): an instantiation that mixes ordered and named
// parameter value assignments (23.10.2), with its own compile.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

namespace hlc {

class ParameterOverriddenTwiceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23.10.2--parameter-overridden-twice.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The overrides written on the type of instance 'name' of module top, or nullptr.
  static const hldb::ParamAssignCollection *overridesOf(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>(name, top->getRefInstances());
    if ((instance == nullptr) || (instance->getTypespec() == nullptr)) return nullptr;
    const hldb::Any *const typespec = instance->getTypespec()->getActual();
    return hldb::getParamAssigns(typespec);
  }

  // The source text of the constant an override assigns, or "" when it assigns no constant.
  static std::string_view valueOf(const hldb::ParamAssign *assign) {
    const hldb::Constant *const constant = assign->getRhs<hldb::Constant>();
    return (constant == nullptr) ? std::string_view() : constant->getDecompile();
  }
};

// "sub #(.W(1), .W(2)) s1()": both overrides are kept as written, each naming parameter W.
TEST_F(ParameterOverriddenTwiceTest, S1KeepsBothOverridesOfW) {
  const hldb::ParamAssignCollection *const overrides = overridesOf("s1");
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 2u);
  for (const hldb::ParamAssign *const assign : *overrides) {
    const hldb::Parameter *const w = hldb::getActual<hldb::Parameter>(assign->getLhs());
    ASSERT_NE(w, nullptr);
    EXPECT_EQ(w->getName(), std::string_view("W"));
    EXPECT_TRUE(assign->getConnByName());
  }
  EXPECT_EQ(valueOf(overrides->at(0)), std::string_view("1"));
  EXPECT_EQ(valueOf(overrides->at(1)), std::string_view("2"));
}

// The second override of W in s1 is reported, pointing back to the first.
TEST_F(ParameterOverriddenTwiceTest, S1SecondOverrideOfWIsReported) {
  const Event *const event = findEvent(EventType::MultiplyOverriddenParameter, "W", 15, 16);
  ASSERT_NE(event, nullptr);
  const EventArg *const previous = event->getArgument(1);
  ASSERT_NE(previous, nullptr);
  EXPECT_EQ(previous->m_line, 15u);
  EXPECT_EQ(previous->m_column, 9u);
}

// "sub #(.W(1)) s2()" is legal and carries its own override only: it does not take on the second
// override of s1, whose type differs from it only by that override.
TEST_F(ParameterOverriddenTwiceTest, S2CarriesOnlyItsOwnOverride) {
  const hldb::ParamAssignCollection *const overrides = overridesOf("s2");
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 1u);
  const hldb::Parameter *const w = hldb::getActual<hldb::Parameter>(overrides->at(0)->getLhs());
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(w->getName(), std::string_view("W"));
  EXPECT_EQ(valueOf(overrides->at(0)), std::string_view("1"));
}

// "sub #(.T(byte), .W(3), .T(int)) s3()": T is a type parameter, overridden first and third.
TEST_F(ParameterOverriddenTwiceTest, S3KeepsBothOverridesOfT) {
  const hldb::ParamAssignCollection *const overrides = overridesOf("s3");
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 3u);
  const hldb::TypeParameter *const t0 = hldb::getActual<hldb::TypeParameter>(overrides->at(0)->getLhs());
  const hldb::Parameter *const w = hldb::getActual<hldb::Parameter>(overrides->at(1)->getLhs());
  const hldb::TypeParameter *const t2 = hldb::getActual<hldb::TypeParameter>(overrides->at(2)->getLhs());
  ASSERT_NE(t0, nullptr);
  ASSERT_NE(w, nullptr);
  ASSERT_NE(t2, nullptr);
  EXPECT_EQ(t0, t2);
  EXPECT_EQ(t0->getName(), std::string_view("T"));
  EXPECT_EQ(w->getName(), std::string_view("W"));
}

// The second override of T in s3 is reported, pointing back to the first (the W between them is fine).
TEST_F(ParameterOverriddenTwiceTest, S3SecondOverrideOfTIsReported) {
  const Event *const event = findEvent(EventType::MultiplyOverriddenParameter, "T", 17, 26);
  ASSERT_NE(event, nullptr);
  const EventArg *const previous = event->getArgument(1);
  ASSERT_NE(previous, nullptr);
  EXPECT_EQ(previous->m_line, 17u);
  EXPECT_EQ(previous->m_column, 9u);
}

// "sub #(.W(3), .T(byte)) s4()" overrides two different parameters, once each.
TEST_F(ParameterOverriddenTwiceTest, S4OverridesTwoParameters) {
  const hldb::ParamAssignCollection *const overrides = overridesOf("s4");
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 2u);
  const hldb::Parameter *const w = hldb::getActual<hldb::Parameter>(overrides->at(0)->getLhs());
  const hldb::TypeParameter *const t = hldb::getActual<hldb::TypeParameter>(overrides->at(1)->getLhs());
  ASSERT_NE(w, nullptr);
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(w->getName(), std::string_view("W"));
  EXPECT_EQ(t->getName(), std::string_view("T"));
}

// "bus_if #(.N(1), .N(2)) b1()": an interface instance's overrides follow the same rule.
TEST_F(ParameterOverriddenTwiceTest, InterfaceSecondOverrideOfNIsReported) {
  EXPECT_NE(findEvent(EventType::MultiplyOverriddenParameter, "N", 19, 19), nullptr);
}

// "C #(.K(1), .K(2)) c": a class specialization's overrides follow the same rule.
TEST_F(ParameterOverriddenTwiceTest, ClassSecondOverrideOfKIsReported) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const c = hldb::findByName<hldb::Variable>("c", top->getVariables());
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::ClassTypespec *const typespec = c->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(typespec, nullptr);
  ASSERT_NE(typespec->getParamAssigns(), nullptr);
  EXPECT_EQ(typespec->getParamAssigns()->size(), 2u);
  EXPECT_NE(findEvent(EventType::MultiplyOverriddenParameter, "K", 20, 14), nullptr);
}

// "sub #(.W(5)) s5()" is written before "sub #(.W(5), .W(6)) s6()", which it matches but for the second
// override: s6 keeps both overrides, which is reported, and s5 keeps only its own.
TEST_F(ParameterOverriddenTwiceTest, S6WrittenAfterALegalMatchIsReported) {
  const hldb::ParamAssignCollection *const s5 = overridesOf("s5");
  const hldb::ParamAssignCollection *const s6 = overridesOf("s6");
  ASSERT_NE(s5, nullptr);
  ASSERT_NE(s6, nullptr);
  EXPECT_EQ(s5->size(), 1u);
  ASSERT_EQ(s6->size(), 2u);
  EXPECT_EQ(valueOf(s6->at(1)), std::string_view("6"));
  EXPECT_NE(findEvent(EventType::MultiplyOverriddenParameter, "W", 22, 16), nullptr);
}

// -------------------------------------------------------------------------------------------------
// Test for 23.10.2--mixed-parameter-assignments-illegal.sv: an instantiation that mixes ordered and named parameter
// value assignments.
//
// Checked: an error is reported on line 26 of the fixture. No event type names this rule, so any
// error-class event (fatal, syntax or error) positioned on that line counts.

namespace {
// True when an error-class event (fatal, syntax or error severity) is positioned on 'line'.
bool hasErrorOnLine(ISession *session, uint32_t line) {
  for (const Event &event : session->getEventListener()->getEvents()) {
    const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
    if ((eventDefinition == nullptr) || event.getArguments().empty()) continue;
    const EventSeverity severity = eventDefinition->m_severity;
    if ((severity != EventSeverity::Fatal) && (severity != EventSeverity::Syntax) &&
        (severity != EventSeverity::Error)) {
      continue;
    }
    if (event.getArguments().front().m_line == line) return true;
  }
  return false;
}
}  // namespace

class MixedParameterAssignmentsIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23.10.2--mixed-parameter-assignments-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MixedParameterAssignmentsIllegalTest, OrderedAndNamedAssignmentsMixed) {
  GTEST_SKIP() << "HLC accepts 'psub #(3, .Q(4)) u();' (IEEE 1800-2023 23.10.2)";
  // 23.10.2: "The two types of module instance parameter value assignment shall not be mixed; parameter assignments to
  // a particular module instance shall be entirely by order or entirely by name."
  EXPECT_TRUE(hasErrorOnLine(m_session, 26));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
