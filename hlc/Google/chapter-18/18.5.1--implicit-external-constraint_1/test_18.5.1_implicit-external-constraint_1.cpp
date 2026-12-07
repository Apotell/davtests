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

// Source under test: tests/Google/chapter-18/18.5.1--implicit-external-constraint_1.sv
//
//   class a;
//       rand int b;
//       constraint c;             // line 18
//   endclass
//
// (no "constraint a::c { ... }" external constraint block anywhere in the file)
//
// IEEE 1800-2023 Sec 18.5.1: "If the implicit form of prototype is used and there is no corresponding
// external constraint block, the constraint shall be treated as an empty constraint and a warning may
// be issued." Unlike the explicit form this is legal: HLC warns that c is treated as empty, and the
// class keeps c as a prototype with no constraint items.
// Arguments: 18.5.1--implicit-external-constraint_1.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {
class ImplicitExternalConstraint1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.1--implicit-external-constraint_1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *findClass() {
    return (m_unit != nullptr) ? hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns()) : nullptr;
  }
};

TEST_F(ImplicitExternalConstraint1Test, ClassAndPropertyExist) {
  const hldb::ClassDefn *const a = findClass();
  ASSERT_NE(a, nullptr);
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", a->getVariables());
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->getRandType(), vpiRand);
}

TEST_F(ImplicitExternalConstraint1Test, PrototypeWithoutBlock) {
  const hldb::ClassDefn *const a = findClass();
  ASSERT_NE(a, nullptr);
  const hldb::Constraint *const c = hldb::findByName<hldb::Constraint>("c", a->getConstraints());
  ASSERT_NE(c, nullptr);
  EXPECT_TRUE(c->getPrototype());
  EXPECT_EQ(c->getExtern(), false);
  EXPECT_EQ(c->getConstraintItems(), nullptr);
}

TEST_F(ImplicitExternalConstraint1Test, MissingExternalBlockReported) {
  EXPECT_NE(findEvent(EventType::CompImplicitEmptyConstraint, "c", 18, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}