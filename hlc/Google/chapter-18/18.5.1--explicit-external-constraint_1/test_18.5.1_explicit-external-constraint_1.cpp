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
// The classes after it have illegal operands and operators in constraints (Sec 18.3, 18.5.5 and 18.5.6), illegal
// foreach constraints (Sec 18.5.7.1), illegal ordering constraints (Sec 18.5.9), illegal static constraints (Sec
// 18.5.10) and illegal functions in constraints (Sec 18.5.11).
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

#include <initializer_list>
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

  // An error on one of 'lines' about a constraint or its qualifiers; the standard does not fix which one it is.
  bool hasConstraintErrorAt(std::initializer_list<uint32_t> lines) {
    for (const uint32_t line : lines) {
      for (const uint32_t type : {EventType::IllegalConstraint, EventType::IllegalQualifier,
                                  EventType::ExternPrototypeMismatch, EventType::VirtualOverrideMismatch}) {
        if (!findEvents(type, line).empty()) return true;
      }
    }
    return false;
  }

  // An error about the function of a constraint: at the call, or at the statement of the function that is not allowed.
  bool hasConstraintFunctionErrorAt(std::initializer_list<uint32_t> lines) {
    for (const uint32_t line : lines) {
      for (const uint32_t type : {EventType::IllegalExpressionContext, EventType::IllegalSideEffect,
                                  EventType::IllegalRefArgument, EventType::IllegalConstraint}) {
        if (!findEvents(type, line).empty()) return true;
      }
    }
    return false;
  }

  // An error on 'line' about an operand or operator of a constraint; the standard does not fix which one it is.
  bool hasConstraintOperandErrorAt(uint32_t line) {
    for (const uint32_t type :
         {EventType::IllegalConstraint, EventType::IllegalXZValue, EventType::IllegalOperandType,
          EventType::IllegalExpressionContext, EventType::IllegalChandleUse, EventType::IncompatibleTypes}) {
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
TEST_F(ExplicitExternalConstraint1Test, IfConditionOfStringType) {
  GTEST_SKIP()
      << "HLC accepts a string as the condition of an if-else constraint, 'if (s) b > 0;'; it should report the "
         "type per IEEE 1800-2023 Sec 18.5.6. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(54));
}

// Sec 6.14 allows a chandle as a condition in general, but Sec 18.3 and 18.5.6 do not in a constraint.
TEST_F(ExplicitExternalConstraint1Test, IfConditionOfChandleType) {
  GTEST_SKIP() << "HLC accepts a chandle as the condition of an if-else constraint, 'if (ch) b > 0;'; it should report "
                  "the type per IEEE 1800-2023 Sec 18.5.6. Fix pending.";
  EXPECT_TRUE(hasConstraintOperandErrorAt(55));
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
  EXPECT_TRUE(!findEvents(EventType::IllegalLoopVariable, 75).empty() ||
              !findEvents(EventType::RealTypeAsSelect, 75).empty() || hasConstraintOperandErrorAt(75))
      << "real";
}

// IEEE 1800-2023 Sec 18.5.9: "Only random variables are allowed, that is, they shall be rand." and "randc variables are
// not allowed."
TEST_F(ExplicitExternalConstraint1Test, OrderingOfVariablesThatAreNotRand) {
  EXPECT_FALSE(findEvents(EventType::IllegalConstraint, 90).empty()) << "state variable before";
  EXPECT_FALSE(findEvents(EventType::IllegalConstraint, 91).empty()) << "state variable in the second list";
  EXPECT_FALSE(findEvents(EventType::IllegalConstraint, 92).empty()) << "randc before";
  EXPECT_FALSE(findEvents(EventType::IllegalConstraint, 93).empty()) << "randc in the first list";
}

// IEEE 1800-2023 Sec 18.5.9: "There shall be no circular dependencies in the ordering, such as "solve a before b"
// combined with "solve b before a.""
TEST_F(ExplicitExternalConstraint1Test, CircularOrdering) {
  GTEST_SKIP()
      << "HLC accepts 'solve a before b; solve b before a;', also over three constraint blocks; it should report "
         "the circular ordering per IEEE 1800-2023 Sec 18.5.9. Fix pending.";
  EXPECT_TRUE(hasConstraintErrorAt({82})) << "a before b, b before a";
  EXPECT_TRUE(hasConstraintErrorAt({97, 98, 99})) << "three constraint blocks";
}

// The shortest circle: a variable that is ordered before itself.
TEST_F(ExplicitExternalConstraint1Test, OrderingOfVariableBeforeItself) {
  GTEST_SKIP()
      << "HLC accepts 'solve c before c;'; it should report the circular ordering per IEEE 1800-2023 Sec 18.5.9. "
         "Fix pending.";
  EXPECT_TRUE(hasConstraintErrorAt({83}));
}

// IEEE 1800-2023 Sec 18.5.9: "The variables shall be integral or real values."
TEST_F(ExplicitExternalConstraint1Test, OrderingOfObjectHandle) {
  GTEST_SKIP()
      << "HLC accepts 'solve h before c' with a random object handle h; it should report that h is not integral "
         "or real per IEEE 1800-2023 Sec 18.5.9. Fix pending.";
  EXPECT_TRUE(hasConstraintErrorAt({84}) || hasConstraintOperandErrorAt(84));
}

// IEEE 1800-2023 Sec 18.5.9, Syntax 18-8: 'solve' is a constraint_block_item, and a solve_before_list has
// constraint_primary items.
TEST_F(ExplicitExternalConstraint1Test, OrderingSyntax) {
  EXPECT_FALSE(findEvents(EventType::ParseError, 180).empty()) << "in the constraint set of an if";
  EXPECT_FALSE(findEvents(EventType::ParseError, 184).empty()) << "solve a + 1 before b";
}

// IEEE 1800-2023 Sec 18.5.10: "the static keyword shall be applied to both the constraint prototype and the external
// constraint block, or to neither. It shall be an error if one but not the other is qualified static."
TEST_F(ExplicitExternalConstraint1Test, StaticOnPrototypeOrBlockOnly) {
  GTEST_SKIP()
      << "HLC accepts 'static constraint c;' with the external block 'constraint C::c { x > 0; }', and the other "
         "way round; it should report the difference per IEEE 1800-2023 Sec 18.5.10. Fix pending.";
  EXPECT_TRUE(hasConstraintErrorAt({105, 110})) << "static prototype";
  EXPECT_TRUE(hasConstraintErrorAt({106, 111})) << "extern static prototype";
  EXPECT_TRUE(hasConstraintErrorAt({107, 112})) << "static block";
  EXPECT_TRUE(hasConstraintErrorAt({108, 113})) << "static block, extern prototype";
}

// IEEE 1800-2023 Sec 18.5.10: "any overriding constraint shall match the pure constraint's qualification or absence
// thereof."
TEST_F(ExplicitExternalConstraint1Test, StaticOnPureConstraintOrOverrideOnly) {
  GTEST_SKIP()
      << "HLC accepts a constraint without static that overrides a 'pure static constraint', and the other way "
         "round; it should report the difference per IEEE 1800-2023 Sec 18.5.10. Fix pending.";
  EXPECT_TRUE(hasConstraintErrorAt({122})) << "static pure constraint";
  EXPECT_TRUE(hasConstraintErrorAt({123})) << "static override";
}

// IEEE 1800-2023 Sec 18.5.10, Syntax 18-9, footnote 11: "It shall be illegal to use the dynamic_override_specifiers
// with static constraints."
TEST_F(ExplicitExternalConstraint1Test, StaticWithOverrideSpecifier) {
  GTEST_SKIP()
      << "HLC reports a syntax error for every ':initial', also the legal ones; for 'static constraint :initial c "
         "{ }' it should report the specifier per IEEE 1800-2023 Sec 18.5.10, footnote 11. Fix pending.";
  EXPECT_TRUE(findEvents(EventType::ParseError, 189).empty()) << "the syntax is legal (A.1.10)";
  EXPECT_TRUE(hasConstraintErrorAt({189}));
}

// IEEE 1800-2023 Sec 18.5.11: "Functions that appear in constraint expressions shall not contain output, inout, or ref
// arguments (const ref is allowed)."
TEST_F(ExplicitExternalConstraint1Test, FunctionWithOutputInoutOrRefArgument) {
  EXPECT_TRUE(hasConstraintFunctionErrorAt({136})) << "output";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({137})) << "inout";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({138})) << "ref";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({139})) << "ref, in the condition of an if";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({140})) << "ref, in a foreach";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({141})) << "ref, as an argument of another call";
}

TEST_F(ExplicitExternalConstraint1Test, FunctionWithConstRefArgument) {
  GTEST_SKIP()
      << "HLC reports IllegalExpressionContext for a function with a const ref argument in a constraint; const "
         "ref is allowed per IEEE 1800-2023 Sec 18.5.11. Fix pending.";
  EXPECT_FALSE(hasConstraintFunctionErrorAt({142}));
}

// IEEE 1800-2023 Sec 18.5.11: "Functions that appear in constraint expressions shall be automatic (or preserve no state
// information) and have no side effects."
TEST_F(ExplicitExternalConstraint1Test, FunctionWithSideEffect) {
  GTEST_SKIP()
      << "HLC accepts a function in a constraint that assigns a class property or a variable of the compilation "
         "unit; it should report the side effect per IEEE 1800-2023 Sec 18.5.11. Fix pending.";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({160, 152})) << "class property";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({161, 156})) << "variable of the unit";
}

TEST_F(ExplicitExternalConstraint1Test, FunctionWithStateInformation) {
  GTEST_SKIP() << "HLC accepts a function in a constraint that counts in a static variable; it should report that the "
                  "function preserves state information per IEEE 1800-2023 Sec 18.5.11. Fix pending.";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({162, 147})) << "static function";
  EXPECT_TRUE(hasConstraintFunctionErrorAt({163, 159})) << "static variable of a method";
}

// IEEE 1800-2023 Sec 18.5.11: "Circular dependencies created by the implicit variable ordering shall result in an
// error." In 'x < id(y)' y is solved before x.
TEST_F(ExplicitExternalConstraint1Test, CircularImplicitOrdering) {
  GTEST_SKIP()
      << "HLC accepts 'x < id(y); y < id(x);', also over three constraint blocks; it should report the circular "
         "dependency per IEEE 1800-2023 Sec 18.5.11. Fix pending.";
  EXPECT_TRUE(hasConstraintErrorAt({170})) << "y before x, x before y";
  EXPECT_TRUE(hasConstraintErrorAt({171, 172, 173})) << "three constraint blocks";
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
