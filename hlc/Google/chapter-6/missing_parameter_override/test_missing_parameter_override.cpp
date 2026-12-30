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

// IEEE 1800-2023 Sec 6.20.1: "If no default value is specified for a parameter of a design element,
// then an overriding parameter value shall be specified in every instantiation of the design element."
// Sec 8.25: the same for each specialization of a parameterized class. Each parameter left without a
// value is reported at the use site.
// Arguments: missing_parameter_override.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/hldb.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class MissingParameterOverrideTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "missing_parameter_override.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  }
};

TEST_F(MissingParameterOverrideTest, S1ReportsW) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "W", 45, 3), nullptr)
      << "sub s1() gives W no value";
}

TEST_F(MissingParameterOverrideTest, S1ReportsT) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "T", 45, 3), nullptr)
      << "sub s1() gives T no type";
}

TEST_F(MissingParameterOverrideTest, S2ReportsT) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "T", 46, 3), nullptr)
      << "sub #(4) s2() gives T no type";
}

TEST_F(MissingParameterOverrideTest, S3ReportsW) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "W", 47, 3), nullptr)
      << "sub #(.T(int)) s3() gives W no value";
}

TEST_F(MissingParameterOverrideTest, InterfaceInstanceReportsK) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "K", 49, 3), nullptr)
      << "I i1() gives K no value";
}

TEST_F(MissingParameterOverrideTest, ExtendsReportsN) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "N", 32, 17), nullptr)
      << "class D extends C gives N no value";
}

TEST_F(MissingParameterOverrideTest, VariableReportsN) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "N", 52, 3), nullptr)
      << "C h1 gives N no value";
}

TEST_F(MissingParameterOverrideTest, TypedefReportsN) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "N", 54, 11), nullptr)
      << "typedef C c_t gives N no value";
}

TEST_F(MissingParameterOverrideTest, PackageClassReportsM) {
  EXPECT_NE(findEvent(EventType::MissingParameterOverride, "M", 55, 3), nullptr)
      << "pkg::P p1 gives M no value";
}

// s4 gives both parameters a value: its typespec carries both overrides, bound to W and T.
TEST_F(MissingParameterOverrideTest, S4OverridesBoth) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const s4 = hldb::findByName<hldb::RefInstance>("s4", top->getRefInstances());
  ASSERT_NE(s4, nullptr);
  ASSERT_NE(s4->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const ts = s4->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(ts, nullptr);
  const hldb::ParamAssignCollection *const overrides = ts->getParamAssigns();
  ASSERT_NE(overrides, nullptr);
  ASSERT_EQ(overrides->size(), 2u);

  const hldb::Any *const w = hldb::getActual(overrides->at(0)->getLhs());
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(w->getAnyType(), hldb::AnyType::Parameter);
  EXPECT_EQ(w->getName(), std::string_view("W"));

  const hldb::Any *const t = hldb::getActual(overrides->at(1)->getLhs());
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getAnyType(), hldb::AnyType::TypeParameter);
  EXPECT_EQ(t->getName(), std::string_view("T"));
}

// W and T are declared without a default.
TEST_F(MissingParameterOverrideTest, SubParametersHaveNoDefault) {
  const hldb::Module *const sub = hldb::findByDefName<hldb::Module>("sub", m_design->getAllModules());
  ASSERT_NE(sub, nullptr);

  const hldb::Parameter *const w = hldb::findByName<hldb::Parameter>("W", sub->getParameters());
  ASSERT_NE(w, nullptr);
  EXPECT_FALSE(w->getLocalParam());
  EXPECT_EQ(w->getExpr(), nullptr);

  const hldb::TypeParameter *const t = hldb::findByName<hldb::TypeParameter>("T", sub->getParameters());
  ASSERT_NE(t, nullptr);
  EXPECT_FALSE(t->getLocalParam());
  EXPECT_EQ(t->getExpr(), nullptr);
}

// 6.20.4: a local parameter cannot be overridden by a parameter value assignment or a defparam.
TEST_F(MissingParameterOverrideTest, LocalParameterOverrideIsReported) {
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "L", 72, 13), nullptr) << "#(.L(5))";
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "L", 75, 12), nullptr) << "defparam u3.L";
}

// 6.20.3: a type parameter cannot be the target of a defparam.
TEST_F(MissingParameterOverrideTest, TypeParameterDefparamIsReported) {
  EXPECT_NE(findEvent(EventType::CannotDefparamTypeParameter, "T", 74, 12), nullptr) << "defparam u1.T";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
