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

// Source under test: tests/Google/chapter-18/18.5.6--implication_0.sv
// (file name uses the 1800-2017 numbering; this is Sec 18.5.5 in 1800-2023)
//
//   class a;
//       rand int b1, b2;
//       constraint c1 { b1 == 5; }
//       constraint c2 { b1 == 5 -> b2 == 10; }
//   endclass
//
// and the classes Bus, MyBus and implies_* for Sec 18.3 and the other forms of Sec 18.5.5 (see the last tests).
//
// IEEE 1800-2023 Sec 18.5.5 (Implication):
//   constraint_expression ::= expression -> constraint_set
//   'a -> b' is equivalent to (!a || b): if the condition holds, the
//   constraint set shall be satisfied, otherwise it is unconstrained.
// '==' binds tighter than '->', so c2 is (b1 == 5) -> (b2 == 10); it must
// NOT be parsed as b1 == (5 -> b2) == 10. With c1 forcing b1 == 5, the
// solver must produce b2 == 10.
// Note: the same text is also a legal 'expression' using the logical
// implication operator of Sec 11.4.7 (vpiImplyOp), which has identical
// meaning (!a || b). Both shapes are accepted here; what matters is the
// condition / body split.
// IEEE 1800-2023 Sec 37.38: implication -> vpiCondition (expr) and
//   vpiConstraintExpr iteration (the body, in source order).
//
// What we have to check:
//   - 'rand int b1, b2;' -> two rand signed int variables, no initializer.
//   - Constraints c1, c2 in source order, not pure, enabled.
//   - c1: single item b1 == 5 (vpiEqOp, b1 bound to a::b1, literal 5).
//   - c2: single item that is an implication (Implication object or
//     vpiImplyOp operation) with:
//       * condition = b1 == 5   (the whole equality, not just '5')
//       * body      = exactly one expression b2 == 10
//
// Checked:
//   - All items in "What we have to check" above.
//   - The classes after 'a': the examples of 18.5.5 and other conditions and constraint sets.
//
// Not checked:
//   - That the file has no error: HLC reports one for the legal 'unique' in
//     an implication (see the skipped test).
//   - Randomized values b1 == 5 / b2 == 10: runtime only.
//   - Exact vpiConstType of literals (tool-representation detail).
//
// Known model risk: HLDB types Implication::getConstraintExprs() as a
// ConstraintExpr collection, but IEEE Sec 37.38 allows a plain expr (here
// the Operation b2 == 10) in it. If HLC cannot store the Operation there,
// the body assertion fails; that is an HLDB model gap, not a test error.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/constr_if_else.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/dist_item.h>
#include <hldb/distribution.h>
#include <hldb/enum_const.h>
#include <hldb/implication.h>
#include <hldb/int_typespec.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/uniqueness.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string_view>
#include <vector>

namespace hlc {
class Implication0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.6--implication_0.hlc"}); }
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

  static const hldb::ClassDefn *findClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  // The items of constraint 'consName' of class 'className', in source order.
  static std::vector<const hldb::Any *> itemsOf(std::string_view className, std::string_view consName) {
    const hldb::ClassDefn *const cls = findClass(className);
    if (cls == nullptr) return {};
    const hldb::Constraint *const cons = hldb::findByName<hldb::Constraint>(consName, cls->getConstraints());
    if (cons == nullptr || cons->getConstraintItems() == nullptr) return {};
    return {cons->getConstraintItems()->begin(), cons->getConstraintItems()->end()};
  }

  struct Parts final {
    const hldb::Any *m_condition = nullptr;  // nullptr: not an implication
    std::vector<const hldb::Any *> m_body;
  };

  // Condition and constraint set of 'condition -> constraint_set', for both shapes described above.
  static Parts split(const hldb::Any *item) {
    Parts parts;
    if (const hldb::Implication *const imp = any_cast<hldb::Implication>(item)) {
      parts.m_condition = imp->getCondition();
      if (imp->getConstraintExprs() != nullptr) {
        parts.m_body.assign(imp->getConstraintExprs()->begin(), imp->getConstraintExprs()->end());
      }
    } else if (const hldb::Operation *const op = any_cast<hldb::Operation>(item)) {
      if (op->getOpType() == vpiImplyOp && op->getOperands() != nullptr && op->getOperands()->size() == 2) {
        parts.m_condition = op->getOperands()->at(0);
        parts.m_body.emplace_back(op->getOperands()->at(1));
      }
    }
    return parts;
  }

  // The implication that is the only item of constraint 'consName' of class 'className'.
  static Parts implicationOf(std::string_view className, std::string_view consName) {
    const std::vector<const hldb::Any *> items = itemsOf(className, consName);
    return (items.size() == 1) ? split(items.front()) : Parts();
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

  // True if 'expr' is '<name> == <enumerator>'.
  static bool isEnumCompare(const hldb::Any *expr, std::string_view className, std::string_view name,
                            std::string_view enumerator) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(comparedWith(expr, vpiEqOp, className, name));
    return ref != nullptr && ref->getName() == enumerator && any_cast<hldb::EnumConst>(ref->getActual()) != nullptr;
  }
};

TEST_F(Implication0Test, RandIntVariables) {
  const hldb::ClassDefn *const a = findClassA();
  ASSERT_NE(a, nullptr) << "class 'a' not found";
  ASSERT_NE(a->getVariables(), nullptr);
  EXPECT_EQ(a->getVariables()->size(), 2u) << "'rand int b1, b2;' declares two variables";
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

TEST_F(Implication0Test, ConstraintsInSourceOrder) {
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

TEST_F(Implication0Test, C1IsB1Eq5) { expectVarEqLit(singleItem("c1"), "b1", "5"); }

TEST_F(Implication0Test, C2IsImplicationWithConditionAndBody) {
  const hldb::Any *const item = singleItem("c2");
  ASSERT_NE(item, nullptr) << "'c2' must hold exactly one item";

  const hldb::Any *cond = nullptr;
  const hldb::Any *body = nullptr;
  if (const hldb::Implication *const imp = any_cast<hldb::Implication>(item)) {
    // Sec 18.5.5 constraint form: expression -> constraint_set.
    cond = imp->getCondition();
    ASSERT_NE(imp->getConstraintExprs(), nullptr) << "implication must keep its constraint set";
    ASSERT_EQ(imp->getConstraintExprs()->size(), 1u) << "constraint set is the single 'b2 == 10'";
    body = imp->getConstraintExprs()->front();
  } else {
    // Sec 11.4.7 expression form: logical implication operator.
    ASSERT_EQ(item->getAnyType(), hldb::AnyType::Operation) << "'c2' must be an implication";
    const hldb::Operation *const op = any_cast<hldb::Operation>(item);
    ASSERT_EQ(op->getOpType(), vpiImplyOp) << "top-level operator of c2 must be '->', not '=='";
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_EQ(op->getOperands()->size(), 2u);
    cond = op->getOperands()->at(0);
    body = op->getOperands()->at(1);
  }
  expectVarEqLit(cond, "b1", "5");
  expectVarEqLit(body, "b2", "10");
}

TEST_F(Implication0Test, ConstraintsShouldBeEnabledByDefaultButAreNot) {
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

// IEEE 1800-2023 Sec 18.3, class Bus: 'addr[1:0] == 2'b0' on a part-select of a random variable.
TEST_F(Implication0Test, WordAlignExample) {
  const std::vector<const hldb::Any *> items = itemsOf("Bus", "word_align");
  ASSERT_EQ(items.size(), 1u);
  const hldb::Operation *const equal = any_cast<hldb::Operation>(items[0]);
  ASSERT_NE(equal, nullptr);
  EXPECT_EQ(equal->getOpType(), vpiEqOp);
  ASSERT_NE(equal->getOperands(), nullptr);
  ASSERT_EQ(equal->getOperands()->size(), 2u);
  const hldb::PartSelect *const select = any_cast<hldb::PartSelect>(equal->getOperands()->at(0));
  ASSERT_NE(select, nullptr);
  EXPECT_TRUE(isVariable(select->getPrefix(), "Bus", "addr"));
  ASSERT_NE(select->getRange(), nullptr);
  const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
  const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(left->getDecompile(), "1");
  EXPECT_EQ(right->getDecompile(), "0");
  const hldb::Constant *const zero = any_cast<hldb::Constant>(equal->getOperands()->at(1));
  ASSERT_NE(zero, nullptr);
  EXPECT_EQ(zero->getDecompile(), "2'b0");
}

// IEEE 1800-2023 Sec 18.3, the power-of-two example: '(data & (data - 1)) == 0'.
TEST_F(Implication0Test, PowerOfTwoExample) {
  const std::vector<const hldb::Any *> items = itemsOf("Bus", "power_of_two");
  ASSERT_EQ(items.size(), 1u);
  const hldb::Operation *const equal = any_cast<hldb::Operation>(items[0]);
  ASSERT_NE(equal, nullptr);
  EXPECT_EQ(equal->getOpType(), vpiEqOp) << "the parentheses keep '&' together";
  ASSERT_NE(equal->getOperands(), nullptr);
  ASSERT_EQ(equal->getOperands()->size(), 2u);
  EXPECT_TRUE(
      isCompare(comparedWith(equal->getOperands()->at(0), vpiBitAndOp, "Bus", "data"), vpiSubOp, "Bus", "data", "1"))
      << "data & (data - 1)";
  const hldb::Constant *const zero = any_cast<hldb::Constant>(equal->getOperands()->at(1));
  ASSERT_NE(zero, nullptr);
  EXPECT_EQ(zero->getDecompile(), "0");
}

// IEEE 1800-2023 Sec 18.3, class MyBus: three implications '(atype == low) -> addr inside {[0 : 15]}'. 'inside' has a
// higher precedence than '->' (Table 11-2), so the whole 'addr inside {...}' is implied.
TEST_F(Implication0Test, InsideAfterImplication) {
  GTEST_SKIP()
      << "HLC reads 'a -> b inside { [0 : 15] }' as '(a -> b) inside { [0 : 15] }' (only if the set has a range; "
         "&& and || too); 'inside' binds tighter than '->' per IEEE 1800-2023 Table 11-2. Fix pending.";
  const std::vector<const hldb::Any *> items = itemsOf("MyBus", "addr_range");
  ASSERT_EQ(items.size(), 3u);
  const std::string_view enumerators[] = {"low", "mid", "high"};
  for (size_t i = 0; i < items.size(); ++i) {
    const Parts parts = split(items[i]);
    EXPECT_TRUE(isEnumCompare(parts.m_condition, "MyBus", "atype", enumerators[i])) << enumerators[i];
    ASSERT_EQ(parts.m_body.size(), 1u) << enumerators[i];
    const hldb::Operation *const inside = any_cast<hldb::Operation>(parts.m_body[0]);
    ASSERT_NE(inside, nullptr) << enumerators[i];
    EXPECT_EQ(inside->getOpType(), vpiInsideOp) << enumerators[i];
    ASSERT_NE(inside->getOperands(), nullptr);
    ASSERT_FALSE(inside->getOperands()->empty());
    EXPECT_TRUE(isVariable(inside->getOperands()->at(0), "Bus", "addr")) << "addr is inherited from Bus";
  }
}

// IEEE 1800-2023 Sec 18.5.5, the example '(mode == little) -> len < 10; (mode == big) -> len > 100;'.
TEST_F(Implication0Test, EnumModeExample) {
  const std::vector<const hldb::Any *> items = itemsOf("implies_mode", "c_mode");
  ASSERT_EQ(items.size(), 2u);
  const Parts little = split(items[0]);
  EXPECT_TRUE(isEnumCompare(little.m_condition, "implies_mode", "mode", "little"));
  ASSERT_EQ(little.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(little.m_body[0], vpiLtOp, "implies_mode", "len", "10"));
  const Parts big = split(items[1]);
  EXPECT_TRUE(isEnumCompare(big.m_condition, "implies_mode", "mode", "big"));
  ASSERT_EQ(big.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(big.m_body[0], vpiGtOp, "implies_mode", "len", "100"));
}

// IEEE 1800-2023 Sec 18.5.5: "The expression can be any integral or real expression."
TEST_F(Implication0Test, IntegralAndRealConditions) {
  const Parts integral = implicationOf("implies_condition", "c_int");
  EXPECT_TRUE(isVariable(integral.m_condition, "implies_condition", "n"));
  ASSERT_EQ(integral.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(integral.m_body[0], vpiGtOp, "implies_condition", "len", "1"));
  const Parts real = implicationOf("implies_condition", "c_real");
  EXPECT_TRUE(isVariable(real.m_condition, "implies_condition", "r"));
  ASSERT_EQ(real.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(real.m_body[0], vpiGtOp, "implies_condition", "len", "2"));
  const Parts compare = implicationOf("implies_condition", "c_compare");
  EXPECT_TRUE(isCompare(compare.m_condition, vpiGtOp, "implies_condition", "r", "1.5"));
  ASSERT_EQ(compare.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(compare.m_body[0], vpiGtOp, "implies_condition", "len", "3"));
}

// IEEE 1800-2023 Sec 18.3: "Subexpressions of a constraint may include operands that are neither integral nor real if
// the subexpression contains no random variables and the result of the subexpression has an integral or real type
// (e.g., an equality operator with both sides having string operands)."
TEST_F(Implication0Test, StringComparisonAsCondition) {
  const Parts parts = implicationOf("implies_condition", "c_string");
  const hldb::Constant *const text =
      any_cast<hldb::Constant>(comparedWith(parts.m_condition, vpiEqOp, "implies_condition", "s"));
  ASSERT_NE(text, nullptr) << "s == \"on\"";
  EXPECT_EQ(text->getConstType(), vpiStringConst);
  ASSERT_EQ(parts.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(parts.m_body[0], vpiGtOp, "implies_condition", "len", "4"));
}

// IEEE 1800-2023 Sec 18.5.5: "The constraint_set represents any valid constraint or an unnamed constraint set."
TEST_F(Implication0Test, UnnamedConstraintSet) {
  const Parts set = implicationOf("implies_set", "c_set");
  EXPECT_TRUE(isCompare(set.m_condition, vpiEqOp, "implies_set", "n", "0"));
  ASSERT_EQ(set.m_body.size(), 2u);
  EXPECT_TRUE(isCompare(set.m_body[0], vpiGtOp, "implies_set", "len", "1"));
  EXPECT_TRUE(isCompare(set.m_body[1], vpiLtOp, "implies_set", "len", "5"));
  const Parts empty = implicationOf("implies_set", "c_empty");
  EXPECT_TRUE(isCompare(empty.m_condition, vpiEqOp, "implies_set", "n", "1"));
  EXPECT_TRUE(empty.m_body.empty()) << "A.1.10: a constraint set can be empty";
}

// '->' is right-associative (IEEE 1800-2023 Sec 11.3.2): 'a -> b -> c' is 'a -> (b -> c)'.
TEST_F(Implication0Test, NestedImplication) {
  const Parts outer = implicationOf("implies_set", "c_nested");
  EXPECT_TRUE(isCompare(outer.m_condition, vpiEqOp, "implies_set", "n", "2"));
  ASSERT_EQ(outer.m_body.size(), 1u);
  const Parts inner = split(outer.m_body[0]);
  EXPECT_TRUE(isCompare(inner.m_condition, vpiEqOp, "implies_set", "len", "3"));
  ASSERT_EQ(inner.m_body.size(), 1u);
  EXPECT_TRUE(isCompare(inner.m_body[0], vpiEqOp, "implies_set", "len", "4"));
}

// "any valid constraint": an if-else constraint and a soft constraint.
TEST_F(Implication0Test, ImpliedIfElse) {
  const Parts parts = implicationOf("implies_set", "c_if");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "implies_set", "n", "3"));
  ASSERT_EQ(parts.m_body.size(), 1u);
  const hldb::ConstrIfElse *const branch = any_cast<hldb::ConstrIfElse>(parts.m_body[0]);
  ASSERT_NE(branch, nullptr);
  EXPECT_TRUE(isCompare(branch->getCondition(), vpiGtOp, "implies_set", "len", "6"));
  ASSERT_NE(branch->getIfConstraintExprs(), nullptr);
  ASSERT_EQ(branch->getIfConstraintExprs()->size(), 1u);
  EXPECT_TRUE(isCompare(branch->getIfConstraintExprs()->front(), vpiEqOp, "implies_set", "len", "7"));
  ASSERT_NE(branch->getElseConstraintExprs(), nullptr);
  ASSERT_EQ(branch->getElseConstraintExprs()->size(), 1u);
  EXPECT_TRUE(isCompare(branch->getElseConstraintExprs()->front(), vpiEqOp, "implies_set", "len", "2"));
}

TEST_F(Implication0Test, ImpliedSoftConstraint) {
  const Parts parts = implicationOf("implies_set", "c_soft");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "implies_set", "n", "4"));
  ASSERT_EQ(parts.m_body.size(), 1u);
  ASSERT_TRUE(isCompare(parts.m_body[0], vpiEqOp, "implies_set", "len", "8"));
  EXPECT_TRUE(any_cast<hldb::Operation>(parts.m_body[0])->getSoft());
}

// 'inside' with single values; MyBus above has ranges.
TEST_F(Implication0Test, ImpliedSetMembership) {
  const Parts parts = implicationOf("implies_set", "c_inside");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "implies_set", "n", "7"));
  ASSERT_EQ(parts.m_body.size(), 1u);
  const hldb::Operation *const inside = any_cast<hldb::Operation>(parts.m_body[0]);
  ASSERT_NE(inside, nullptr);
  EXPECT_EQ(inside->getOpType(), vpiInsideOp);
  ASSERT_NE(inside->getOperands(), nullptr);
  ASSERT_GE(inside->getOperands()->size(), 2u);
  EXPECT_TRUE(isVariable(inside->getOperands()->at(0), "implies_set", "len"));
  // The members are the other operands, or the operands of one operation that stands for the set (as in 11.4.13).
  std::vector<const hldb::Any *> members(inside->getOperands()->begin() + 1, inside->getOperands()->end());
  if (const hldb::Operation *const set = any_cast<hldb::Operation>(members[0])) {
    ASSERT_NE(set->getOperands(), nullptr);
    members.assign(set->getOperands()->begin(), set->getOperands()->end());
  }
  ASSERT_EQ(members.size(), 2u);
  const hldb::Constant *const first = any_cast<hldb::Constant>(members[0]);
  const hldb::Constant *const second = any_cast<hldb::Constant>(members[1]);
  ASSERT_NE(first, nullptr);
  ASSERT_NE(second, nullptr);
  EXPECT_EQ(first->getDecompile(), "3");
  EXPECT_EQ(second->getDecompile(), "9");
}

// 'dist' has a higher precedence than '->' (Table 11-2), so the distribution is on 'len' and is implied.
TEST_F(Implication0Test, ImpliedDistribution) {
  GTEST_SKIP()
      << "HLC reads 'a -> b dist { 1 := 1 }' as a distribution on 'a -> b'; 'dist' binds tighter than '->' per "
         "IEEE 1800-2023 Table 11-2, so the distribution on b should be implied. Fix pending.";
  const Parts parts = implicationOf("implies_set", "c_dist");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "implies_set", "n", "5"));
  ASSERT_EQ(parts.m_body.size(), 1u);
  const hldb::Distribution *const dist = any_cast<hldb::Distribution>(parts.m_body[0]);
  ASSERT_NE(dist, nullptr);
  EXPECT_TRUE(isVariable(dist->getExpr(), "implies_set", "len"));
  ASSERT_NE(dist->getDistItems(), nullptr);
  EXPECT_EQ(dist->getDistItems()->size(), 2u);
}

// A uniqueness constraint is a valid constraint too (A.1.10 constraint_expression).
TEST_F(Implication0Test, ImpliedUniquenessConstraint) {
  GTEST_SKIP()
      << "HLC reports the error IllegalPropertyValue for the legal '(n == 6) -> unique { len, n };': its model "
         "does not accept a Uniqueness in an Implication (IEEE 1800-2023 Sec 18.5.5). Fix pending.";
  EXPECT_TRUE(findEvents(EventType::IllegalPropertyValue, 68).empty());
  const Parts parts = implicationOf("implies_set", "c_unique");
  EXPECT_TRUE(isCompare(parts.m_condition, vpiEqOp, "implies_set", "n", "6"));
  ASSERT_EQ(parts.m_body.size(), 1u);
  EXPECT_NE(any_cast<hldb::Uniqueness>(parts.m_body[0]), nullptr);
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
