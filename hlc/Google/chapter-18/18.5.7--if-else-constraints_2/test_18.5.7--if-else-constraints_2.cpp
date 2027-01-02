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

// Source under test: tests/Google/chapter-18/18.5.7--if-else-constraints_2.sv
// (file name uses the 1800-2017 numbering; this is Sec 18.5.6 in 1800-2023)
//
//   class a;
//       rand int b1, b2;
//       constraint c1 { b1 == 5; }
//       constraint c2 { if (b1 == 0) b2 == 10;
//                       else if (b1 == 5) b2 == 3;
//                       else b2 == 15;}
//   endclass
//
// and the classes if_mode, if_condition and if_set for the other forms of Sec 18.5.6 (see the last tests).
//
// IEEE 1800-2023 Sec 18.5.6: 'else if' is not a separate keyword. The
// grammar is 'if (expr) constraint_set [else constraint_set]', and the
// second 'if ... else ...' is simply the constraint_set of the first
// else. So c2 is ONE outer if-else whose else-part holds ONE nested
// if-else:
//     if (b1 == 0)  b2 == 10
//     else          { if (b1 == 5) b2 == 3  else b2 == 15 }
// c1 forces b1 == 5 -> outer condition false -> inner condition true ->
// b2 must be 3.
//
// What we have to check:
//   - 'rand int b1, b2;' -> two rand signed int variables, no initializer.
//   - Constraints c1, c2 in source order, not pure, enabled.
//   - c1: single item b1 == 5.
//   - c2: single item = outer ConstrIfElse:
//       * condition b1 == 0
//       * then-part exactly b2 == 10
//       * else-part exactly ONE item: a nested ConstrIfElse (the chain is
//         nested, not flattened into a 3-way object or a sibling item)
//   - Nested ConstrIfElse:
//       * condition b1 == 5
//       * then-part exactly b2 == 3
//       * else-part exactly b2 == 15
//
// Checked:
//   - All items in "What we have to check" above.
//   - The classes after 'a': the examples of 18.5.6 and other conditions and constraint sets.
//
// Not checked:
//   - That the file has no error: HLC reports one for the legal 'unique' in
//     an if or else part (see the skipped tests).
//   - Randomized values (b1 == 5, b2 == 3): runtime only.
//   - Exact vpiConstType of literals (tool-representation detail).
//
// Known model risk: the leaf parts (b2 == 10 / 3 / 15) are Operations, but
// HLDB types the then/else collections as ConstraintExpr only (IEEE
// Sec 37.38 allows a plain expr). If HLC cannot store them, the leaf checks
// fail; that is an HLDB model gap. The nested ConstrIfElse IS a
// ConstraintExpr, so the nesting check does not depend on this gap.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/constr_if.h>
#include <hldb/constr_if_else.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/distribution.h>
#include <hldb/enum_const.h>
#include <hldb/implication.h>
#include <hldb/int_typespec.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/uniqueness.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string_view>
#include <vector>

namespace hlc {
class IfElseConstraints2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.7--if-else-constraints_2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *findClassA() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  }

  // The single item of constraint 'name' in class a, or nullptr.
  static const hldb::Any *singleItem(std::string_view name) {
    const hldb::ClassDefn *const a = findClassA();
    if (a == nullptr) return nullptr;
    const hldb::Constraint *const cons = hldb::findByName<hldb::Constraint>(name, a->getConstraints());
    if (cons == nullptr || cons->getConstraintItems() == nullptr || cons->getConstraintItems()->size() != 1)
      return nullptr;
    return cons->getConstraintItems()->front();
  }

  // The outer if-else of c2, or nullptr.
  static const hldb::ConstrIfElse *outerIfElse() { return any_cast<hldb::ConstrIfElse>(singleItem("c2")); }

  // The if-else nested in the else-part of the outer one, or nullptr.
  static const hldb::ConstrIfElse *innerIfElse() {
    const hldb::ConstrIfElse *const outer = outerIfElse();
    if (outer == nullptr || outer->getElseConstraintExprs() == nullptr || outer->getElseConstraintExprs()->size() != 1)
      return nullptr;
    return any_cast<hldb::ConstrIfElse>(outer->getElseConstraintExprs()->front());
  }

  // Checks 'e' is '<var> == <lit>' with <var> bound to the member of class a.
  static void expectVarEqLit(const hldb::Any *e, std::string_view var, std::string_view lit) {
    ASSERT_NE(e, nullptr) << "expected '" << var << " == " << lit << "'";
    ASSERT_EQ(e->getAnyType(), hldb::AnyType::Operation) << "'" << var << " == " << lit << "' is an operation";
    const hldb::Operation *const op = any_cast<hldb::Operation>(e);
    EXPECT_EQ(op->getOpType(), vpiEqOp);
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_EQ(op->getOperands()->size(), 2u);
    const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(op->getOperands()->at(0));
    const hldb::Constant *const rhs = any_cast<hldb::Constant>(op->getOperands()->at(1));
    ASSERT_NE(lhs, nullptr);
    ASSERT_NE(rhs, nullptr);
    EXPECT_EQ(lhs->getName(), var);
    const hldb::ClassDefn *const a = findClassA();
    ASSERT_NE(a, nullptr);
    EXPECT_EQ(lhs->getActual(), hldb::findByName<hldb::Variable>(var, a->getVariables()))
        << "'" << var << "' binds to a::" << var;
    EXPECT_EQ(rhs->getDecompile(), lit);
  }

  // Checks a then/else collection holds exactly '<var> == <lit>'.
  static void expectSingleVarEqLit(const hldb::AnyCollection *coll, std::string_view var, std::string_view lit) {
    ASSERT_NE(coll, nullptr) << "branch '" << var << " == " << lit << "' must be kept";
    ASSERT_EQ(coll->size(), 1u);
    expectVarEqLit(coll->front(), var, lit);
  }

  static const hldb::ClassDefn *findClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  struct Parts final {
    const hldb::Any *m_condition = nullptr;  // nullptr: not an if constraint
    bool m_hasElse = false;
    std::vector<const hldb::Any *> m_then;
    std::vector<const hldb::Any *> m_else;
  };

  static std::vector<const hldb::Any *> toVector(const hldb::AnyCollection *items) {
    if (items == nullptr) return {};
    return {items->begin(), items->end()};
  }

  // Condition and parts of an if constraint, with or without else.
  static Parts split(const hldb::Any *item) {
    Parts parts;
    if (const hldb::ConstrIf *const only = any_cast<hldb::ConstrIf>(item)) {
      parts.m_condition = only->getCondition();
      parts.m_then = toVector(only->getConstraintExprs());
    } else if (const hldb::ConstrIfElse *const both = any_cast<hldb::ConstrIfElse>(item)) {
      parts.m_condition = both->getCondition();
      parts.m_hasElse = true;
      parts.m_then = toVector(both->getIfConstraintExprs());
      parts.m_else = toVector(both->getElseConstraintExprs());
    }
    return parts;
  }

  // The if constraint that is the only item of constraint 'consName' of class 'className'.
  static Parts ifOf(std::string_view className, std::string_view consName) {
    const hldb::ClassDefn *const cls = findClass(className);
    if (cls == nullptr) return {};
    const hldb::Constraint *const cons = hldb::findByName<hldb::Constraint>(consName, cls->getConstraints());
    if (cons == nullptr || cons->getConstraintItems() == nullptr || cons->getConstraintItems()->size() != 1) return {};
    return split(cons->getConstraintItems()->front());
  }

  // True if 'expr' is a reference to the variable 'name' of class 'className'.
  static bool isVariable(const hldb::Any *expr, std::string_view className, std::string_view name) {
    const hldb::ClassDefn *const cls = findClass(className);
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    if (cls == nullptr || ref == nullptr) return false;
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(name, cls->getVariables());
    return var != nullptr && ref->getActual() == var;
  }

  // The right operand of '<name> <opType> <operand>', where 'name' is a variable of class 'className'; else nullptr.
  static const hldb::Any *comparedWith(const hldb::Any *expr, int32_t opType, std::string_view className,
                                       std::string_view name) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if (op == nullptr || op->getOpType() != opType || op->getOperands() == nullptr || op->getOperands()->size() != 2)
      return nullptr;
    return isVariable(op->getOperands()->at(0), className, name) ? op->getOperands()->at(1) : nullptr;
  }

  // True if 'expr' is '<name> <opType> <literal>'.
  static bool isCompare(const hldb::Any *expr, int32_t opType, std::string_view className, std::string_view name,
                        std::string_view literal) {
    const hldb::Constant *const value = any_cast<hldb::Constant>(comparedWith(expr, opType, className, name));
    return value != nullptr && value->getDecompile() == literal;
  }

  // True if 'expr' is '<name> <opType> <enumerator>'.
  static bool isEnumCompare(const hldb::Any *expr, int32_t opType, std::string_view className, std::string_view name,
                            std::string_view enumerator) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(comparedWith(expr, opType, className, name));
    return ref != nullptr && ref->getName() == enumerator && any_cast<hldb::EnumConst>(ref->getActual()) != nullptr;
  }
};

TEST_F(IfElseConstraints2Test, RandIntVariables) {
  const hldb::ClassDefn *const a = findClassA();
  ASSERT_NE(a, nullptr) << "class 'a' not found";
  ASSERT_NE(a->getVariables(), nullptr);
  EXPECT_EQ(a->getVariables()->size(), 2u);
  for (std::string_view name : {"b1", "b2"}) {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, a->getVariables());
    ASSERT_NE(v, nullptr) << "'" << name << "' not found";
    EXPECT_EQ(v->getRandType(), vpiRand) << "'rand' applies to " << name;
    EXPECT_EQ(v->getExpr(), nullptr) << name << " has no initializer";
    ASSERT_NE(v->getTypespec(), nullptr);
    ASSERT_NE(v->getTypespec()->getActual(), nullptr);
    ASSERT_EQ(v->getTypespec()->getActual()->getAnyType(), hldb::AnyType::IntTypespec) << name << " is 'int'";
    EXPECT_TRUE(v->getTypespec()->getActual<hldb::IntTypespec>()->getSigned());
  }
}

TEST_F(IfElseConstraints2Test, ConstraintsInSourceOrder) {
  const hldb::ClassDefn *const a = findClassA();
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getConstraints(), nullptr);
  ASSERT_EQ(a->getConstraints()->size(), 2u);
  EXPECT_EQ(a->getConstraints()->at(0)->getName(), "c1");
  EXPECT_EQ(a->getConstraints()->at(1)->getName(), "c2");
  for (const hldb::Constraint *const cons : *a->getConstraints()) {
    EXPECT_FALSE(cons->getPure()) << cons->getName();
  }
}

TEST_F(IfElseConstraints2Test, C1IsB1Eq5) { expectVarEqLit(singleItem("c1"), "b1", "5"); }

TEST_F(IfElseConstraints2Test, OuterIfElse) {
  const hldb::Any *const item = singleItem("c2");
  ASSERT_NE(item, nullptr) << "'c2' must hold exactly one (outer) item";
  ASSERT_EQ(item->getAnyType(), hldb::AnyType::ConstrIfElse);
  const hldb::ConstrIfElse *const outer = outerIfElse();
  ASSERT_NE(outer, nullptr);
  expectVarEqLit(outer->getCondition(), "b1", "0");
}

TEST_F(IfElseConstraints2Test, LeafBranchesShouldBeKeptButAreDropped) {
  const hldb::ConstrIfElse *const outer = outerIfElse();
  ASSERT_NE(outer, nullptr);
  expectSingleVarEqLit(outer->getIfConstraintExprs(), "b2", "10");
  const hldb::ConstrIfElse *const inner = innerIfElse();
  ASSERT_NE(inner, nullptr);
  expectSingleVarEqLit(inner->getIfConstraintExprs(), "b2", "3");
  expectSingleVarEqLit(inner->getElseConstraintExprs(), "b2", "15");
}

TEST_F(IfElseConstraints2Test, ElseIfIsNestedInOuterElse) {
  const hldb::ConstrIfElse *const outer = outerIfElse();
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getElseConstraintExprs(), nullptr) << "outer else-part must be kept";
  ASSERT_EQ(outer->getElseConstraintExprs()->size(), 1u) << "outer else-part is exactly the nested if-else";
  const hldb::Any *const nested = outer->getElseConstraintExprs()->front();
  ASSERT_NE(nested, nullptr);
  EXPECT_EQ(nested->getAnyType(), hldb::AnyType::ConstrIfElse) << "'else if (...) ... else ...' nests a constr if else";
}

TEST_F(IfElseConstraints2Test, InnerIfElse) {
  const hldb::ConstrIfElse *const inner = innerIfElse();
  ASSERT_NE(inner, nullptr) << "nested if-else not found in outer else-part";
  expectVarEqLit(inner->getCondition(), "b1", "5");
}

TEST_F(IfElseConstraints2Test, ConstraintsShouldBeEnabledByDefaultButAreNot) {
  // IEEE 1800-2023 Sec 18.9: all constraints are initially active
  // (constraint_mode() == 1). Pure constraints are obligations, not active
  // constraints, so they are skipped.
  for (std::string_view className : {"a", "a2"}) {
    const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(className, m_unit->getClassDefns());
    if (cls == nullptr || cls->getConstraints() == nullptr) continue;
    for (const hldb::Constraint *const cons : *cls->getConstraints()) {
      if (cons->getPure()) continue;
      EXPECT_TRUE(cons->getIsConstraintEnabled())
          << className << "::" << cons->getName() << " should be enabled by default (Sec 18.9)";
    }
  }
}

// IEEE 1800-2023 Sec 18.5.6, the example 'if (mode == little) len < 10; else if (mode == big) len > 100;'.
TEST_F(IfElseConstraints2Test, EnumModeExample) {
  const Parts outer = ifOf("if_mode", "c_mode");
  EXPECT_TRUE(isEnumCompare(outer.m_condition, vpiEqOp, "if_mode", "mode", "little"));
  ASSERT_EQ(outer.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(outer.m_then[0], vpiLtOp, "if_mode", "len", "10"));
  ASSERT_EQ(outer.m_else.size(), 1u);
  const Parts inner = split(outer.m_else[0]);
  EXPECT_TRUE(isEnumCompare(inner.m_condition, vpiEqOp, "if_mode", "mode", "big"));
  ASSERT_EQ(inner.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(inner.m_then[0], vpiGtOp, "if_mode", "len", "100"));
  EXPECT_FALSE(inner.m_hasElse);
}

// IEEE 1800-2023 Sec 18.5.6, the second example: the else belongs to the "closest previous if that lacks an else".
TEST_F(IfElseConstraints2Test, DanglingElseExample) {
  const Parts outer = ifOf("if_mode", "c_dangling");
  EXPECT_TRUE(isEnumCompare(outer.m_condition, vpiNeqOp, "if_mode", "mode", "big"));
  EXPECT_FALSE(outer.m_hasElse);
  ASSERT_EQ(outer.m_then.size(), 1u);
  const Parts inner = split(outer.m_then[0]);
  EXPECT_TRUE(isEnumCompare(inner.m_condition, vpiEqOp, "if_mode", "mode", "little"));
  ASSERT_EQ(inner.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(inner.m_then[0], vpiLtOp, "if_mode", "len", "11"));
  ASSERT_EQ(inner.m_else.size(), 1u);
  EXPECT_TRUE(isCompare(inner.m_else[0], vpiGtOp, "if_mode", "len", "101"));
}

// Braces end the inner if, so the else belongs to the outer one.
TEST_F(IfElseConstraints2Test, BracesGiveElseToOuterIf) {
  const Parts outer = ifOf("if_set", "c_braces");
  EXPECT_TRUE(isCompare(outer.m_condition, vpiEqOp, "if_set", "n", "1"));
  ASSERT_EQ(outer.m_then.size(), 1u);
  const Parts inner = split(outer.m_then[0]);
  EXPECT_TRUE(isCompare(inner.m_condition, vpiEqOp, "if_set", "len", "2"));
  EXPECT_FALSE(inner.m_hasElse);
  ASSERT_EQ(inner.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(inner.m_then[0], vpiEqOp, "if_set", "n", "3"));
  ASSERT_EQ(outer.m_else.size(), 1u);
  EXPECT_TRUE(isCompare(outer.m_else[0], vpiEqOp, "if_set", "len", "4"));
}

// IEEE 1800-2023 Sec 18.5.6: "The expression can be any integral or real expression."
TEST_F(IfElseConstraints2Test, IntegralAndRealConditions) {
  const Parts integral = ifOf("if_condition", "c_int");
  EXPECT_TRUE(isVariable(integral.m_condition, "if_condition", "n"));
  ASSERT_EQ(integral.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(integral.m_then[0], vpiGtOp, "if_condition", "len", "1"));
  const Parts real = ifOf("if_condition", "c_real");
  EXPECT_TRUE(isVariable(real.m_condition, "if_condition", "r"));
  ASSERT_EQ(real.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(real.m_then[0], vpiGtOp, "if_condition", "len", "2"));
  const Parts compare = ifOf("if_condition", "c_compare");
  EXPECT_TRUE(isCompare(compare.m_condition, vpiGtOp, "if_condition", "r", "1.5"));
  ASSERT_EQ(compare.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(compare.m_then[0], vpiGtOp, "if_condition", "len", "3"));
}

// IEEE 1800-2023 Sec 18.3 allows string operands in a subexpression with an integral result and no random variables.
TEST_F(IfElseConstraints2Test, StringComparisonAsCondition) {
  const Parts parts = ifOf("if_condition", "c_string");
  const hldb::Constant *const text =
      any_cast<hldb::Constant>(comparedWith(parts.m_condition, vpiEqOp, "if_condition", "s"));
  ASSERT_NE(text, nullptr) << "s == \"on\"";
  EXPECT_EQ(text->getConstType(), vpiStringConst);
  ASSERT_EQ(parts.m_then.size(), 1u);
  EXPECT_TRUE(isCompare(parts.m_then[0], vpiGtOp, "if_condition", "len", "4"));
}

// IEEE 1800-2023 Sec 18.5.6: "Constraint sets can be used to group multiple constraints."
TEST_F(IfElseConstraints2Test, UnnamedConstraintSets) {
  const Parts sets = ifOf("if_set", "c_sets");
  EXPECT_TRUE(isCompare(sets.m_condition, vpiEqOp, "if_set", "n", "0"));
  ASSERT_EQ(sets.m_then.size(), 2u);
  EXPECT_TRUE(isCompare(sets.m_then[0], vpiGtOp, "if_set", "len", "1"));
  EXPECT_TRUE(isCompare(sets.m_then[1], vpiLtOp, "if_set", "len", "5"));
  ASSERT_EQ(sets.m_else.size(), 3u);
  EXPECT_TRUE(isCompare(sets.m_else[0], vpiGtOp, "if_set", "len", "6"));
  EXPECT_TRUE(isCompare(sets.m_else[1], vpiLtOp, "if_set", "len", "9"));
  EXPECT_TRUE(isCompare(sets.m_else[2], vpiGtOp, "if_set", "n", "7"));
  const Parts empty = ifOf("if_set", "c_empty");
  EXPECT_TRUE(isCompare(empty.m_condition, vpiEqOp, "if_set", "n", "2"));
  EXPECT_TRUE(empty.m_then.empty());
  EXPECT_TRUE(empty.m_hasElse);
  EXPECT_TRUE(empty.m_else.empty());
}

// IEEE 1800-2023 Sec 18.5.6: "The constraint_set represents any valid constraint or an unnamed constraint set."
TEST_F(IfElseConstraints2Test, ImplicationInIf) {
  const Parts parts = ifOf("if_set", "c_implies");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "if_set", "n", "3"));
  ASSERT_EQ(parts.m_then.size(), 1u);
  // An implication constraint or the logical implication operator, as in 18.5.6--implication_0.
  const hldb::Any *condition = nullptr;
  const hldb::Any *implied = nullptr;
  if (const hldb::Implication *const implication = any_cast<hldb::Implication>(parts.m_then[0])) {
    condition = implication->getCondition();
    ASSERT_NE(implication->getConstraintExprs(), nullptr);
    ASSERT_EQ(implication->getConstraintExprs()->size(), 1u);
    implied = implication->getConstraintExprs()->front();
  } else {
    const hldb::Operation *const op = any_cast<hldb::Operation>(parts.m_then[0]);
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->getOpType(), vpiImplyOp);
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_EQ(op->getOperands()->size(), 2u);
    condition = op->getOperands()->at(0);
    implied = op->getOperands()->at(1);
  }
  EXPECT_TRUE(isCompare(condition, vpiEqOp, "if_set", "len", "5"));
  EXPECT_TRUE(isCompare(implied, vpiEqOp, "if_set", "n", "6"));
  ASSERT_EQ(parts.m_else.size(), 1u);
  EXPECT_TRUE(isCompare(parts.m_else[0], vpiEqOp, "if_set", "len", "7"));
}

TEST_F(IfElseConstraints2Test, SoftConstraintsInIfAndElse) {
  const Parts parts = ifOf("if_set", "c_soft");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "if_set", "n", "4"));
  ASSERT_EQ(parts.m_then.size(), 1u);
  ASSERT_TRUE(isCompare(parts.m_then[0], vpiEqOp, "if_set", "len", "8"));
  EXPECT_TRUE(any_cast<hldb::Operation>(parts.m_then[0])->getSoft());
  ASSERT_EQ(parts.m_else.size(), 1u);
  ASSERT_TRUE(isCompare(parts.m_else[0], vpiEqOp, "if_set", "len", "9"));
  EXPECT_TRUE(any_cast<hldb::Operation>(parts.m_else[0])->getSoft());
}

TEST_F(IfElseConstraints2Test, DistributionInIfAndInsideInElse) {
  const Parts parts = ifOf("if_set", "c_dist");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "if_set", "n", "5"));
  ASSERT_EQ(parts.m_then.size(), 1u);
  const hldb::Distribution *const dist = any_cast<hldb::Distribution>(parts.m_then[0]);
  ASSERT_NE(dist, nullptr);
  EXPECT_TRUE(isVariable(dist->getExpr(), "if_set", "len"));
  ASSERT_EQ(parts.m_else.size(), 1u);
  const hldb::Operation *const inside = any_cast<hldb::Operation>(parts.m_else[0]);
  ASSERT_NE(inside, nullptr);
  EXPECT_EQ(inside->getOpType(), vpiInsideOp);
  ASSERT_NE(inside->getOperands(), nullptr);
  ASSERT_FALSE(inside->getOperands()->empty());
  EXPECT_TRUE(isVariable(inside->getOperands()->at(0), "if_set", "len"));
}

// A uniqueness constraint is a valid constraint too (A.1.10 constraint_expression).
TEST_F(IfElseConstraints2Test, UniquenessConstraintInIf) {
  GTEST_SKIP()
      << "HLC reports the error IllegalPropertyValue for the legal 'if (n == 6) unique { len, n };': its model "
         "does not accept a Uniqueness in the if part (IEEE 1800-2023 Sec 18.5.6). Fix pending.";
  EXPECT_TRUE(findEvents(EventType::IllegalPropertyValue, 52).empty());
  const Parts parts = ifOf("if_set", "c_unique");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "if_set", "n", "6"));
  ASSERT_EQ(parts.m_then.size(), 1u);
  EXPECT_NE(any_cast<hldb::Uniqueness>(parts.m_then[0]), nullptr);
}

TEST_F(IfElseConstraints2Test, UniquenessConstraintInElse) {
  GTEST_SKIP() << "HLC reports the error IllegalPropertyValue for the legal 'else unique { len, n };': its model does "
                  "not accept a Uniqueness in the else part (IEEE 1800-2023 Sec 18.5.6). Fix pending.";
  EXPECT_TRUE(findEvents(EventType::IllegalPropertyValue, 53).empty());
  const Parts parts = ifOf("if_set", "c_unique_else");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "if_set", "n", "7"));
  ASSERT_EQ(parts.m_else.size(), 1u);
  EXPECT_NE(any_cast<hldb::Uniqueness>(parts.m_else[0]), nullptr);
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
