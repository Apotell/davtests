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

// ---------------------------------------------------------------------------
// SV source under test: tests/Google/chapter-18/18.5.13--constraint-guards_0.sv
// (IEEE 1800-2017 18.5.13 == IEEE 1800-2023 18.5.12 "Constraint guards",
// which is the text used here)
//
//   class b;
//       int d1;
//   endclass
//
//   class a;
//       rand int b1;
//       b next;
//
//       constraint c1 { if (next == null) b1 == 5; }
//   endclass
//
// ---------------------------------------------------------------------------
// WHAT WE HAVE TO CHECK (derived from the SV text + IEEE 1800-2023 only):
//   1. The file is legal -> no fatal/syntax/error.
//   2. Class 'b' declares one plain (non-rand) variable 'int d1'.
//   3. Class 'a' declares:
//        - 'rand int b1'  -> vpiRand, int typespec,
//        - 'b next'       -> a class handle whose type binds to class 'b',
//          and is NOT rand (vpiNotRand). This matters: 18.5.12 says guard
//          expressions may only involve constants, STATE variables and
//          object handle comparisons, so 'next' must be a state variable.
//   4. Class 'a' has exactly one constraint 'c1': parent 'a', non-static
//      (vpiAutomatic == 1, 37.34 detail 1), active, in-body.
//   5. c1 has one item, an 'if' constraint WITHOUT else (37.38 "constr if",
//      not "constr if else"):
//        - its condition is the handle comparison "next == null": vpiEqOp,
//          left operand binds to the handle 'next', right operand is the
//          constant null (vpiConstType == vpiNullConst),
//        - its body holds exactly one constraint expression, the hard
//          equality "b1 == 5" bound to b1.
//
// CHECKED (TEST_F below):
//   - items 1 to 5.
//   - the classes after 'a': the examples of 18.5.12, and guards with two
//     handles, a negation, and the loop variable of a foreach.
//
// NOT CHECKED (and why):
//   - The guard's 4-state (FALSE/TRUE/ERROR/RANDOM) evaluation and
//     "constraint is eliminated when the guard is FALSE": these happen when
//     randomize() runs; there is no call here (see constraint-guards_1 for
//     the run-time result b1 == 5 when next is null).
// ---------------------------------------------------------------------------

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/constr_foreach.h>
#include <hldb/constr_if.h>
#include <hldb/constr_if_else.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/implication.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace {
hldb::AnyType typespecKind(const hldb::Variable *var) {
  const hldb::RefTypespec *const ref = var->getTypespec();
  if ((ref == nullptr) || (ref->getActual() == nullptr)) return hldb::AnyType::Any;
  return ref->getActual()->getAnyType();
}

const hldb::ClassDefn *classOf(const hldb::Variable *var) {
  if ((var == nullptr) || (var->getTypespec() == nullptr)) return nullptr;
  const hldb::ClassTypespec *const ts = var->getTypespec()->getActual<hldb::ClassTypespec>();
  return (ts == nullptr) ? nullptr : ts->getClassDefn();
}

// Checks that 'expr' is a reference named like 'var' that binds to 'var'.
void expectRefTo(const hldb::Any *expr, const hldb::Variable *var) {
  ASSERT_NE(expr, nullptr);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
  ASSERT_NE(ref, nullptr) << "operand should be a reference to '" << var->getName() << "'";
  EXPECT_EQ(ref->getName(), var->getName());
  EXPECT_EQ(ref->getActual(), static_cast<const hldb::Any *>(var))
      << "reference '" << ref->getName() << "' should bind to the class variable";
}
}  // namespace

namespace hlc {
class ConstraintGuards0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.13--constraint-guards_0.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  const hldb::ClassDefn *getClass(std::string_view name) const {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  const hldb::Variable *findVariable(std::string_view className, std::string_view name) const {
    const hldb::ClassDefn *const cls = getClass(className);
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, cls->getVariables());
  }

  // The only item of constraint 'consName' of class 'className'.
  const hldb::Any *findItem(std::string_view className, std::string_view consName) const {
    const hldb::ClassDefn *const cls = getClass(className);
    if (cls == nullptr) return nullptr;
    const hldb::Constraint *const cons = hldb::findByName<hldb::Constraint>(consName, cls->getConstraints());
    if (cons == nullptr || cons->getConstraintItems() == nullptr) return nullptr;
    return (cons->getConstraintItems()->size() == 1) ? cons->getConstraintItems()->front() : nullptr;
  }

  // The guard and the only guarded constraint of 'item'. An implication may also be stored as the operator '->'.
  struct Guard {
    const hldb::Any *m_predicate = nullptr;
    const hldb::Any *m_guarded = nullptr;
  };
  template <typename T>
  static Guard guardOf(const T *constraint) {
    Guard guard;
    guard.m_predicate = constraint->getCondition();
    if (constraint->getConstraintExprs() != nullptr && constraint->getConstraintExprs()->size() == 1) {
      guard.m_guarded = constraint->getConstraintExprs()->front();
    }
    return guard;
  }
  static Guard split(const hldb::Any *item) {
    if (const hldb::ConstrIf *const constrIf = any_cast<hldb::ConstrIf>(item)) return guardOf(constrIf);
    if (const hldb::Implication *const implication = any_cast<hldb::Implication>(item)) return guardOf(implication);
    return {operand(item, vpiImplyOp, 0), operand(item, vpiImplyOp, 1)};
  }

  // Operand 'index' of 'expr' if it is a binary operation of type 'opType'.
  static const hldb::Any *operand(const hldb::Any *expr, int32_t opType, size_t index) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if (op == nullptr || op->getOpType() != opType || op->getOperands() == nullptr) return nullptr;
    return (op->getOperands()->size() == 2) ? op->getOperands()->at(index) : nullptr;
  }

  static bool isReference(const hldb::Any *expr, const hldb::Any *actual) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    return ref != nullptr && actual != nullptr && ref->getActual() == actual;
  }

  // 'object.member'
  static bool isMember(const hldb::Any *expr, const hldb::Variable *object, const hldb::Variable *member) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    return ref != nullptr && ref->getPathElems() != nullptr && ref->getPathElems()->size() == 2 &&
           isReference(ref->getPathElems()->at(0), object) && isReference(ref->getPathElems()->at(1), member);
  }

  static bool isLiteral(const hldb::Any *expr, std::string_view text) {
    const hldb::Constant *const constant = any_cast<hldb::Constant>(expr);
    return constant != nullptr && constant->getDecompile() == text;
  }

  static bool isNull(const hldb::Any *expr) {
    const hldb::Constant *const constant = any_cast<hldb::Constant>(expr);
    return constant != nullptr && constant->getConstType() == vpiNullConst;
  }

  // 'n < next.n' of class SList
  void expectSorted(const hldb::Any *expr) const {
    const hldb::Variable *const n = findVariable("SList", "n");
    EXPECT_TRUE(isReference(operand(expr, vpiLtOp, 0), n));
    EXPECT_TRUE(isMember(operand(expr, vpiLtOp, 1), findVariable("SList", "next"), n));
  }

  // The predicate subexpressions of examples 1 to 3, and their guarded constraint 'x+y == 10'.
  void expectRandomPredicate(const hldb::Any *expr) const {
    EXPECT_TRUE(isReference(operand(expr, vpiLtOp, 0), findVariable("C", "x")));
    EXPECT_TRUE(isReference(operand(expr, vpiLtOp, 1), findVariable("C", "y")));
  }
  void expectComparedMembers(const hldb::Any *expr) const {
    const hldb::Variable *const x = findVariable("D", "x");
    EXPECT_TRUE(isMember(operand(expr, vpiGtOp, 0), findVariable("C", "a"), x));
    EXPECT_TRUE(isMember(operand(expr, vpiGtOp, 1), findVariable("C", "b"), x));
  }
  void expectMemberIsFive(const hldb::Any *expr) const {
    EXPECT_TRUE(isMember(operand(expr, vpiEqOp, 0), findVariable("C", "a"), findVariable("D", "x")));
    EXPECT_TRUE(isLiteral(operand(expr, vpiEqOp, 1), "5"));
  }
  void expectSumIsTen(const hldb::Any *expr) const {
    const hldb::Any *const sum = operand(expr, vpiEqOp, 0);
    EXPECT_TRUE(isReference(operand(sum, vpiAddOp, 0), findVariable("C", "x")));
    EXPECT_TRUE(isReference(operand(sum, vpiAddOp, 1), findVariable("C", "y")));
    EXPECT_TRUE(isLiteral(operand(expr, vpiEqOp, 1), "10"));
  }
};

// Check 1: legal file.
TEST_F(ConstraintGuards0Test, CompilerReportsNoErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0) << "a handle-vs-null guard is legal (IEEE 1800-2023 Sec 18.5.12)";
}

// Check 2: class 'b' has a plain 'int d1'.
TEST_F(ConstraintGuards0Test, ClassBHasPlainIntD1) {
  const hldb::ClassDefn *const clsB = getClass("b");
  ASSERT_NE(clsB, nullptr) << "class 'b' not found";
  ASSERT_NE(clsB->getVariables(), nullptr);
  EXPECT_EQ(clsB->getVariables()->size(), 1u);
  const hldb::Variable *const d1 = hldb::findByName<hldb::Variable>("d1", clsB->getVariables());
  ASSERT_NE(d1, nullptr) << "variable 'd1' not found";
  EXPECT_EQ(d1->getRandType(), vpiNotRand) << "d1 is not declared rand";
  EXPECT_EQ(typespecKind(d1), hldb::AnyType::IntTypespec);
  EXPECT_EQ(clsB->getConstraints(), nullptr) << "class 'b' declares no constraints";
}

// Check 3: class 'a' has 'rand int b1' and the state handle 'b next'.
TEST_F(ConstraintGuards0Test, ClassAHasRandB1AndStateHandleNext) {
  const hldb::ClassDefn *const cls = getClass("a");
  ASSERT_NE(cls, nullptr) << "class 'a' not found";
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 2u);

  const hldb::Variable *const b1 = hldb::findByName<hldb::Variable>("b1", cls->getVariables());
  ASSERT_NE(b1, nullptr) << "variable 'b1' not found";
  EXPECT_EQ(b1->getRandType(), vpiRand);
  EXPECT_EQ(typespecKind(b1), hldb::AnyType::IntTypespec);

  const hldb::Variable *const next = hldb::findByName<hldb::Variable>("next", cls->getVariables());
  ASSERT_NE(next, nullptr) << "variable 'next' not found";
  EXPECT_EQ(next->getRandType(), vpiNotRand) << "next is a state variable (18.5.12 guards use state variables)";
  EXPECT_EQ(classOf(next), getClass("b")) << "next is a handle of class 'b'";
}

// Check 4: one constraint c1.
TEST_F(ConstraintGuards0Test, ClassAHasOneConstraintC1) {
  const hldb::ClassDefn *const cls = getClass("a");
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getConstraints(), nullptr);
  ASSERT_EQ(cls->getConstraints()->size(), 1u);
  const hldb::Constraint *const c1 = cls->getConstraints()->at(0);
  EXPECT_EQ(c1->getName(), "c1");
  EXPECT_EQ(c1->getParent(), static_cast<const hldb::Any *>(cls));
  EXPECT_TRUE(c1->getAutomatic()) << "not static, so vpiAutomatic is 1 (37.34 detail 1)";
  EXPECT_TRUE(c1->getIsConstraintEnabled()) << "initially active (18.9)";
  EXPECT_EQ(c1->getAccessType(), 0);
}

// Check 5: c1 is "if (next == null) b1 == 5;".
TEST_F(ConstraintGuards0Test, C1IsIfNextIsNullThenB1EqualsFive) {
  const hldb::ClassDefn *const cls = getClass("a");
  ASSERT_NE(cls, nullptr);
  const hldb::Variable *const b1 = hldb::findByName<hldb::Variable>("b1", cls->getVariables());
  const hldb::Variable *const next = hldb::findByName<hldb::Variable>("next", cls->getVariables());
  ASSERT_NE(b1, nullptr);
  ASSERT_NE(next, nullptr);

  const hldb::Constraint *const c1 = hldb::findByName<hldb::Constraint>("c1", cls->getConstraints());
  ASSERT_NE(c1, nullptr);
  ASSERT_NE(c1->getConstraintItems(), nullptr);
  ASSERT_EQ(c1->getConstraintItems()->size(), 1u);
  const hldb::Any *const item = c1->getConstraintItems()->at(0);
  ASSERT_NE(item, nullptr);
  EXPECT_EQ(item->getAnyType(), hldb::AnyType::ConstrIf) << "'if' without 'else' is a constr if (37.38)";
  const hldb::ConstrIf *const guard = any_cast<hldb::ConstrIf>(item);
  ASSERT_NE(guard, nullptr);

  // Guard: object handle comparison "next == null".
  const hldb::Operation *const cond = any_cast<hldb::Operation>(guard->getCondition());
  ASSERT_NE(cond, nullptr) << "guard condition is 'next == null'";
  EXPECT_EQ(cond->getOpType(), vpiEqOp);
  ASSERT_NE(cond->getOperands(), nullptr);
  ASSERT_EQ(cond->getOperands()->size(), 2u);
  expectRefTo(cond->getOperands()->at(0), next);
  const hldb::Constant *const nullLiteral = any_cast<hldb::Constant>(cond->getOperands()->at(1));
  ASSERT_NE(nullLiteral, nullptr) << "right operand of the guard is the constant null";
  EXPECT_EQ(nullLiteral->getConstType(), vpiNullConst);

  // Guarded constraint: "b1 == 5".
  ASSERT_NE(guard->getConstraintExprs(), nullptr);
  ASSERT_EQ(guard->getConstraintExprs()->size(), 1u) << "the guard protects exactly one constraint";
  const hldb::Operation *const eq = any_cast<hldb::Operation>(guard->getConstraintExprs()->at(0));
  ASSERT_NE(eq, nullptr);
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  EXPECT_FALSE(eq->getSoft());
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  expectRefTo(eq->getOperands()->at(0), b1);
  const hldb::Constant *const five = any_cast<hldb::Constant>(eq->getOperands()->at(1));
  ASSERT_NE(five, nullptr);
  EXPECT_EQ(five->getDecompile(), "5");
}
// The sorted list of IEEE 1800-2023 Sec 18.5.12: 'n < next.n' without a guard, which fails only at run time.
TEST_F(ConstraintGuards0Test, SortedListWithoutGuard) { expectSorted(findItem("SList", "sort")); }

// "This error condition can be avoided by writing a predicate expression to guard against that condition", and "Both
// implication ( ->) and if...else can be used as guards."
TEST_F(ConstraintGuards0Test, SortedListWithGuard) {
  const hldb::Variable *const next = findVariable("SList", "next");
  for (std::string_view name : {"sort_if", "sort_implied"}) {
    SCOPED_TRACE(name);
    const Guard guard = split(findItem("SList", name));
    EXPECT_TRUE(isReference(operand(guard.m_predicate, vpiNeqOp, 0), next));
    EXPECT_TRUE(isNull(operand(guard.m_predicate, vpiNeqOp, 1)));
    expectSorted(guard.m_guarded);
  }

  const hldb::ConstrIfElse *const ifElse = any_cast<hldb::ConstrIfElse>(findItem("SList", "sort_else"));
  ASSERT_NE(ifElse, nullptr);
  EXPECT_TRUE(isReference(operand(ifElse->getCondition(), vpiEqOp, 0), next));
  EXPECT_TRUE(isNull(operand(ifElse->getCondition(), vpiEqOp, 1)));
  ASSERT_NE(ifElse->getIfConstraintExprs(), nullptr);
  ASSERT_EQ(ifElse->getIfConstraintExprs()->size(), 1u);
  const hldb::Any *const last = ifElse->getIfConstraintExprs()->front();
  EXPECT_TRUE(isReference(operand(last, vpiLtOp, 0), findVariable("SList", "n")));
  EXPECT_TRUE(isLiteral(operand(last, vpiLtOp, 1), "100"));
  ASSERT_NE(ifElse->getElseConstraintExprs(), nullptr);
  ASSERT_EQ(ifElse->getElseConstraintExprs()->size(), 1u);
  expectSorted(ifElse->getElseConstraintExprs()->front());
}

// Example 1: "connected by disjunction"; '||' is left associative.
TEST_F(ConstraintGuards0Test, DisjunctionExample) {
  const Guard guard = split(findItem("C", "c1"));
  const hldb::Any *const first = operand(guard.m_predicate, vpiLogOrOp, 0);
  expectRandomPredicate(operand(first, vpiLogOrOp, 0));
  expectComparedMembers(operand(first, vpiLogOrOp, 1));
  expectMemberIsFive(operand(guard.m_predicate, vpiLogOrOp, 1));
  expectSumIsTen(guard.m_guarded);
}

// Example 2: "connected by conjunction".
TEST_F(ConstraintGuards0Test, ConjunctionExample) {
  const Guard guard = split(findItem("C", "c2"));
  const hldb::Any *const first = operand(guard.m_predicate, vpiLogAndOp, 0);
  expectRandomPredicate(operand(first, vpiLogAndOp, 0));
  expectComparedMembers(operand(first, vpiLogAndOp, 1));
  expectMemberIsFive(operand(guard.m_predicate, vpiLogAndOp, 1));
  expectSumIsTen(guard.m_guarded);
}

// Example 3: a disjunction in parentheses in a conjunction.
TEST_F(ConstraintGuards0Test, MixedExample) {
  const Guard guard = split(findItem("C", "c3"));
  expectRandomPredicate(operand(guard.m_predicate, vpiLogAndOp, 0));
  const hldb::Any *const second = operand(guard.m_predicate, vpiLogAndOp, 1);
  expectComparedMembers(operand(second, vpiLogOrOp, 0));
  expectMemberIsFive(operand(second, vpiLogOrOp, 1));
  expectSumIsTen(guard.m_guarded);
}

// "comparisons between two handles or a handle and the constant null", and the negation of a predicate.
TEST_F(ConstraintGuards0Test, HandleComparisonAndNegation) {
  const hldb::Variable *const v = findVariable("guard_forms", "v");
  const hldb::Variable *const d1 = findVariable("guard_forms", "d1");
  const Guard handles = split(findItem("guard_forms", "c_handles"));
  EXPECT_TRUE(isReference(operand(handles.m_predicate, vpiEqOp, 0), d1));
  EXPECT_TRUE(isReference(operand(handles.m_predicate, vpiEqOp, 1), findVariable("guard_forms", "d2")));
  EXPECT_TRUE(isReference(operand(handles.m_guarded, vpiEqOp, 0), v));
  EXPECT_TRUE(isLiteral(operand(handles.m_guarded, vpiEqOp, 1), "1"));

  const Guard negated = split(findItem("guard_forms", "c_not"));
  const hldb::Operation *const negation = any_cast<hldb::Operation>(negated.m_predicate);
  ASSERT_NE(negation, nullptr);
  EXPECT_EQ(negation->getOpType(), vpiNotOp);
  ASSERT_NE(negation->getOperands(), nullptr);
  ASSERT_EQ(negation->getOperands()->size(), 1u);
  EXPECT_TRUE(isReference(operand(negation->getOperands()->at(0), vpiEqOp, 0), d1));
  EXPECT_TRUE(isNull(operand(negation->getOperands()->at(0), vpiEqOp, 1)));
  EXPECT_TRUE(isReference(operand(negated.m_guarded, vpiGtOp, 0), v));
  EXPECT_TRUE(isMember(operand(negated.m_guarded, vpiGtOp, 1), d1, findVariable("D", "x")));
}

// "iterative constraints (see 18.5.7) also consider loop variables and the size of the array being iterated as state
// variables". The size needs the built-in methods, see 18.5.8.2--array-reduction-iterative-constraints_0.
TEST_F(ConstraintGuards0Test, GuardInForeach) {
  const hldb::ConstrForeach *const loop = any_cast<hldb::ConstrForeach>(findItem("guard_forms", "c_loop"));
  ASSERT_NE(loop, nullptr);
  ASSERT_NE(loop->getLoopVars(), nullptr);
  ASSERT_EQ(loop->getLoopVars()->size(), 1u);
  const hldb::Any *const k = loop->getLoopVars()->front();
  ASSERT_NE(loop->getConstraintExprs(), nullptr);
  ASSERT_EQ(loop->getConstraintExprs()->size(), 1u);
  const Guard guard = split(loop->getConstraintExprs()->front());
  EXPECT_TRUE(isReference(operand(guard.m_predicate, vpiLtOp, 0), k));
  EXPECT_TRUE(isReference(operand(guard.m_predicate, vpiLtOp, 1), findVariable("guard_forms", "count")));
  const hldb::BitSelect *const element = any_cast<hldb::BitSelect>(operand(guard.m_guarded, vpiGtOp, 0));
  ASSERT_NE(element, nullptr) << "list[k]";
  EXPECT_TRUE(isReference(element->getPrefix(), findVariable("guard_forms", "list")));
  EXPECT_TRUE(isReference(element->getIndex(), k));
  EXPECT_TRUE(isLiteral(operand(guard.m_guarded, vpiGtOp, 1), "7"));
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
