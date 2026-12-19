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

// IEEE 1800-2023 Sec 23.10.2: an ordered parameter value assignment assigns the parameters in the order
// they are declared, and local parameters "are not considered part of the ordered list for parameter
// value assignment, even if the local parameter appears in a module's parameter_port_list".
// In module sub only A is overridable (Sec 6.20.4: no parameter keyword follows the localparam, so B, C
// and D are all local). So in "sub #(10, 20) s1()" (line 35) 10 goes to A and 20 has no parameter to go
// to; "sub #(10) s2()" (36) is legal. Module noparam has no parameter, so the 5 of "noparam #(5) n1()"
// (37) has none either, and class C has one, so the byte of "C #(int, byte) c" (38) has none.
// "sub #(10, 20) s3()" (39) repeats s1, and its 20 is in error the same way.
// Arguments: too_many_parameter_overrides.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class TooManyParameterOverridesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "too_many_parameter_overrides.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The overrides written on the type of instance 'name' of module top, or nullptr.
  static const hldb::ParamAssignCollection *overridesOf(std::string_view name) {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    if (top == nullptr) return nullptr;
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>(name, top->getRefInstances());
    if ((instance == nullptr) || (instance->getTypespec() == nullptr)) return nullptr;
    const hldb::ModuleTypespec *const typespec = instance->getTypespec()->getActual<hldb::ModuleTypespec>();
    return (typespec == nullptr) ? nullptr : typespec->getParamAssigns();
  }

  // The source text of the constant an override assigns, or "" when it assigns no constant.
  static std::string_view valueOf(const hldb::ParamAssign *assign) {
    const hldb::Constant *const constant = assign->getRhs<hldb::Constant>();
    return (constant == nullptr) ? std::string_view() : constant->getDecompile();
  }
};

// "sub #(10, 20) s1()": 10 is assigned to A, the only overridable parameter of sub.
TEST_F(TooManyParameterOverridesTest, S1AssignsTenToA) {
  const hldb::ParamAssignCollection *const overrides = overridesOf("s1");
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 2u);
  const hldb::Parameter *const a = hldb::getActual<hldb::Parameter>(overrides->at(0)->getLhs());
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getName(), std::string_view("A"));
  EXPECT_FALSE(a->getLocalParam());
  EXPECT_EQ(valueOf(overrides->at(0)), std::string_view("10"));
  EXPECT_EQ(valueOf(overrides->at(1)), std::string_view("20"));
}

// The 20 of "sub #(10, 20) s1()" has no parameter to go to.
TEST_F(TooManyParameterOverridesTest, S1TwentyIsReported) {
  EXPECT_NE(findEvent(EventType::CompTooManyParameterOverrides, "sub", 35, 13), nullptr);
}

// "sub #(10) s2()" is legal and carries its own override only: it does not take on the extra override
// of s1, whose type differs from it only by that override.
TEST_F(TooManyParameterOverridesTest, S2CarriesOnlyItsOwnOverride) {
  const hldb::ParamAssignCollection *const overrides = overridesOf("s2");
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 1u);
  const hldb::Parameter *const a = hldb::getActual<hldb::Parameter>(overrides->at(0)->getLhs());
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getName(), std::string_view("A"));
  EXPECT_EQ(valueOf(overrides->at(0)), std::string_view("10"));
}

// "sub #(10, 20) s3()" writes the same overrides as s1, and its 20 is in error just the same.
TEST_F(TooManyParameterOverridesTest, S3TwentyIsReported) {
  EXPECT_NE(findEvent(EventType::CompTooManyParameterOverrides, "sub", 39, 13), nullptr);
}

// Module noparam has no parameter: the 5 of "noparam #(5) n1()" has none to go to.
TEST_F(TooManyParameterOverridesTest, NoparamFiveIsReported) {
  EXPECT_NE(findEvent(EventType::CompTooManyParameterOverrides, "noparam", 37, 13), nullptr);
}

// Class C has one parameter, T: "C #(int, byte) c" assigns int to T, and byte has no parameter to go to.
TEST_F(TooManyParameterOverridesTest, ClassIntGoesToT) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const c = hldb::findByName<hldb::Variable>("c", top->getVariables());
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::ClassTypespec *const typespec = c->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(typespec, nullptr);
  const hldb::ParamAssignCollection *const overrides = typespec->getParamAssigns();
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 2u);
  const hldb::TypeParameter *const t = hldb::getActual<hldb::TypeParameter>(overrides->at(0)->getLhs());
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getName(), std::string_view("T"));
}

TEST_F(TooManyParameterOverridesTest, ClassByteIsReported) {
  EXPECT_NE(findEvent(EventType::CompTooManyParameterOverrides, "C", 38, 12), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
