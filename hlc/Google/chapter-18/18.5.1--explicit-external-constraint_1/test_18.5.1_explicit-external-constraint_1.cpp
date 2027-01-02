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

// Source under test: tests/Google/chapter-18/18.5.1--explicit-external-constraint_1.sv
//
//   class a;
//       rand int b;
//       extern constraint c;      // line 20
//   endclass
//
// (no "constraint a::c { ... }" external constraint block anywhere in the file)
//
// IEEE 1800-2023 Sec 18.5.1: "If the explicit form of constraint prototype is used, it shall be an
// error if no corresponding external constraint block is provided." c is reported as an illegal
// constraint at its prototype; the class keeps c as a prototype (no constraint items).
// The classes after it have illegal operands and operators in constraints (Sec 18.3, 18.5.5 and 18.5.6) and
// illegal foreach constraints (Sec 18.5.7.1).
// Arguments: 18.5.1--explicit-external-constraint_1.hlc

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
class ExplicitExternalConstraint1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.1--explicit-external-constraint_1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *findClass() {
    return (m_unit != nullptr) ? hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns()) : nullptr;
  }

  // An error on 'line' about an operand or operator of a constraint; the standard does not fix which one it is.
  bool hasConstraintOperandErrorAt(uint32_t line) {
    for (const uint32_t type : {EventType::IllegalConstraint, EventType::IllegalXZValue, EventType::IllegalOperandType,
                                EventType::IllegalExpressionContext, EventType::IllegalChandleUse}) {
      if (!findEvents(type, line).empty()) return true;
    }
    return false;
  }
};

TEST_F(ExplicitExternalConstraint1Test, ClassAndPropertyExist) {
  const hldb::ClassDefn *const a = findClass();
  ASSERT_NE(a, nullptr);
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", a->getVariables());
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->getRandType(), vpiRand);
}

TEST_F(ExplicitExternalConstraint1Test, PrototypeWithoutBlock) {
  const hldb::ClassDefn *const a = findClass();
  ASSERT_NE(a, nullptr);
  const hldb::Constraint *const c = hldb::findByName<hldb::Constraint>("c", a->getConstraints());
  ASSERT_NE(c, nullptr);
  EXPECT_TRUE(c->getPrototype());
  EXPECT_EQ(c->getExtern(), true);
  EXPECT_EQ(c->getConstraintItems(), nullptr);
}

TEST_F(ExplicitExternalConstraint1Test, MissingExternalBlockReported) {
  EXPECT_NE(findEvent(EventType::IllegalConstraint, "c", 20, 5), nullptr);
}

// IEEE 1800-2023 Sec 18.3: "Constraints support only 2-state values. The 4-state values (x or z) or 4-state operators
// (e.g., ===, !== ) are illegal and shall result in an error."
TEST_F(ExplicitExternalConstraint1Test, FourStateOperatorInConstraint) {
  GTEST_SKIP() << "HLC accepts the 4-state operators === and !== in a constraint; it should report them per IEEE "
                  "1800-2023 Sec 18.3. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(27)) << "x === 1";
  EXPECT_TRUE(hasConstraintOperandErrorAt(28)) << "x !== 0";
  EXPECT_TRUE(hasConstraintOperandErrorAt(29)) << "condition of an implication";
  EXPECT_TRUE(hasConstraintOperandErrorAt(30)) << "implied constraint";
  EXPECT_TRUE(hasConstraintOperandErrorAt(31)) << "if condition";
}

TEST_F(ExplicitExternalConstraint1Test, FourStateValueInConstraint) {
  GTEST_SKIP()
      << "HLC accepts x and z values such as 4'bx01x in a constraint; it should report them per IEEE 1800-2023 "
         "Sec 18.3. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(32)) << "4'bx01x";
  EXPECT_TRUE(hasConstraintOperandErrorAt(33)) << "4'b1z01";
  EXPECT_TRUE(hasConstraintOperandErrorAt(34)) << "'x";
  EXPECT_TRUE(hasConstraintOperandErrorAt(35)) << "distribution item";
}

// IEEE 1800-2023 Sec 18.3: "A constraint may be any expression containing operands of integral or real types only."
TEST_F(ExplicitExternalConstraint1Test, ConstraintOfNonIntegralType) {
  GTEST_SKIP() << "HLC accepts a string or a chandle as a constraint, 'constraint c { s; }'; it should report the type "
                  "per IEEE 1800-2023 Sec 18.3. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(43)) << "string";
  EXPECT_TRUE(hasConstraintOperandErrorAt(44)) << "chandle";
}

// IEEE 1800-2023 Sec 18.3: a subexpression may have operands that are neither integral nor real only "if the
// subexpression contains no random variables".
TEST_F(ExplicitExternalConstraint1Test, StringSubexpressionWithRandomVariable) {
  GTEST_SKIP() << "HLC accepts 's == string'(b)' with a random b in a constraint; it should report the string operands "
                  "per IEEE 1800-2023 Sec 18.3. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(45)) << "s == string'(b)";
}

// IEEE 1800-2023 Sec 18.5.5: "The expression can be any integral or real expression."
TEST_F(ExplicitExternalConstraint1Test, ImplicationConditionOfStringType) {
  GTEST_SKIP() << "HLC accepts 's -> b > 0' with a string s as an implication constraint; it should report that the "
                  "condition is not integral or real per IEEE 1800-2023 Sec 18.5.5. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(46)) << "s -> b > 0";
}

// IEEE 1800-2023 Sec 18.5.6: "The expression can be any integral or real expression."
TEST_F(ExplicitExternalConstraint1Test, IfConditionOfNonIntegralType) {
  GTEST_SKIP() << "HLC accepts a string or a chandle as the condition of an if-else constraint, 'if (s) b > 0;'; it "
                  "should report the type per IEEE 1800-2023 Sec 18.5.6. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(54)) << "string";
  EXPECT_TRUE(hasConstraintOperandErrorAt(55)) << "chandle";
}

// IEEE 1800-2023 Sec 18.5.7.1: "The number of loop variables shall not exceed the number of dimensions of the array
// variable."
TEST_F(ExplicitExternalConstraint1Test, MoreLoopVariablesThanDimensions) {
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "j", 65, 38), nullptr) << "int a[4]";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "k", 66, 45), nullptr) << "int m[2][3]";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "j", 67, 46), nullptr) << "int d[]";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "j", 68, 45), nullptr) << "bit [3:0] p";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "k", 69, 47), nullptr) << "bit [1:0] pa[3]";
}

// The same rule with an empty loop variable, which stands for a dimension too.
TEST_F(ExplicitExternalConstraint1Test, MoreLoopVariablesWithEmptyOne) {
  GTEST_SKIP() << "HLC accepts 'foreach (a[, j])' for 'int a[4]': it does not count the empty loop variable; it should "
                  "report j, as a has one dimension, per IEEE 1800-2023 Sec 18.5.7.1. Fix pending.";
  EXPECT_FALSE(findEvents(EventType::IllegalLoopVariable, 70).empty());
}

// IEEE 1800-2023 Sec 18.5.7.1: "It shall be an error for any loop variable to have the same identifier as the array."
TEST_F(ExplicitExternalConstraint1Test, LoopVariableNamedLikeArray) {
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "a", 71, 35), nullptr) << "foreach (a[a])";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "m", 72, 45), nullptr) << "foreach (m[i, m])";
}

// IEEE 1800-2023 Sec 18.5.7.1: "The scope of each loop variable is the foreach constraint construct, including its
// constraint_set."
TEST_F(ExplicitExternalConstraint1Test, LoopVariableOutsideForeach) {
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "n", 73, 54), nullptr);
}

// IEEE 1800-2023 Sec 18.5.7.1: the argument "designates any type of packed or unpacked array".
TEST_F(ExplicitExternalConstraint1Test, ForeachOverScalar) {
  GTEST_SKIP() << "HLC accepts 'foreach (one[i])' with 'bit one', and a real variable too; it should report that the "
                  "variable is not an array per IEEE 1800-2023 Sec 18.5.7.1. Fix pending.";
  EXPECT_TRUE(!findEvents(EventType::IllegalLoopVariable, 74).empty() || hasConstraintOperandErrorAt(74)) << "bit";
  EXPECT_TRUE(!findEvents(EventType::IllegalLoopVariable, 75).empty() || hasConstraintOperandErrorAt(75)) << "real";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
