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

// Source under test: tests/Google/chapter-18/18.5.5--uniqueness-constraints_0.sv
// (file name uses the 1800-2017 numbering; this is Sec 18.5.4 in 1800-2023)
//
//   class a;
//       rand int b1, b2;
//       constraint c1 { b1 inside {3, 10}; }
//       constraint c2 { b2 inside {3, 10}; }
//       constraint c3 { unique {b1, b2}; }
//   endclass
//
// and the classes unique_slice, unique_types and unique_few (see the last tests).
//
// IEEE 1800-2023 Sec 18.5.4 (Uniqueness constraints):
//   - 'unique { range_list }' makes every member of the group take a
//     different value after randomization.
//   - Each member shall be a singular integral/real variable (or unpacked
//     array / slice); all members shall be of equivalent type.
//   - "No randc variable shall appear in the group."
//   - A group with fewer than two members has no effect.
// Here b1, b2 are both 'rand int' -> legal group of 2. Together with c1/c2
// the only solutions are (b1,b2) = (3,10) or (10,3).
//
// What we have to check:
//   - 'rand int b1, b2;' declares TWO variables and 'rand' applies to BOTH.
//   - Both are int (signed), i.e. equivalent types as Sec 18.5.4 requires.
//   - Three constraints c1, c2, c3 kept in source order (Sec 37.34 det. 4).
//   - c1: b1 inside {3, 10} -> vpiInsideOp, operands b1, 3, 10.
//   - c2: b2 inside {3, 10} -> vpiInsideOp, operands b2, 3, 10.
//   - c3: one Uniqueness item whose value ranges are exactly ref b1, ref b2
//     (in order, bound to the class members).
//   - No randc in the unique group (both members are vpiRand).
//   - No illegal-constraint error.
//
// Checked:
//   - All items in "What we have to check" above.
//
// Not checked:
//   - Whether the 'inside' set / 'unique' group is stored as flat operands or
//     wrapped in one list operation: IEEE does not fix this, so both are
//     accepted. The items themselves and their order are still checked.
//   - The randomized pair (3,10)/(10,3): runtime only.
//   - Exact vpiConstType of the literals (tool-representation detail).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/int_typespec.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/uniqueness.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string_view>
#include <vector>

namespace hlc {
class UniquenessConstraints0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.5--uniqueness-constraints_0.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *findClassA() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  }

  static const hldb::Variable *findVariable(std::string_view name) {
    const hldb::ClassDefn *const a = findClassA();
    return (a == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, a->getVariables());
  }

  // Checks constraint 'consName' is exactly '<varName> inside {3, 10}'.
  static void expectInside3And10(std::string_view consName, std::string_view varName) {
    const hldb::ClassDefn *const a = findClassA();
    ASSERT_NE(a, nullptr);
    const hldb::Constraint *const cons = hldb::findByName<hldb::Constraint>(consName, a->getConstraints());
    ASSERT_NE(cons, nullptr) << "constraint '" << consName << "' not found";
    EXPECT_FALSE(cons->getPure());
    ASSERT_NE(cons->getConstraintItems(), nullptr);
    ASSERT_EQ(cons->getConstraintItems()->size(), 1u);
    const hldb::Operation *const op = any_cast<hldb::Operation>(cons->getConstraintItems()->front());
    ASSERT_NE(op, nullptr) << consName << ": item is an 'inside' operation";
    EXPECT_EQ(op->getOpType(), vpiInsideOp);
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_FALSE(op->getOperands()->empty());
    const std::vector<const hldb::Any *> items = insideSetItems(op);
    ASSERT_EQ(items.size(), 2u) << consName << ": set {3, 10} keeps both values";
    const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(op->getOperands()->at(0));
    ASSERT_NE(lhs, nullptr);
    EXPECT_EQ(lhs->getName(), varName);
    EXPECT_EQ(lhs->getActual(), findVariable(varName));
    const hldb::Constant *const v0 = any_cast<hldb::Constant>(items[0]);
    const hldb::Constant *const v1 = any_cast<hldb::Constant>(items[1]);
    ASSERT_NE(v0, nullptr);
    ASSERT_NE(v1, nullptr);
    EXPECT_EQ(v0->getDecompile(), "3");
    EXPECT_EQ(v1->getDecompile(), "10");
  }

  // Items of the range list of '<expr> inside {...}', in source order. They
  // are either the operands after the first, or the operands of a single
  // list operation that is the second operand.
  static std::vector<const hldb::Any *> insideSetItems(const hldb::Operation *op) {
    std::vector<const hldb::Any *> items;
    if (op->getOperands() == nullptr || op->getOperands()->size() < 2) return items;
    if (op->getOperands()->size() == 2) {
      const hldb::Operation *const list = any_cast<hldb::Operation>(op->getOperands()->at(1));
      if (list != nullptr) {
        if (list->getOperands() != nullptr) {
          for (const hldb::Any *const item : *list->getOperands()) items.emplace_back(item);
        }
        return items;
      }
    }
    for (size_t i = 1; i < op->getOperands()->size(); ++i) items.emplace_back(op->getOperands()->at(i));
    return items;
  }

  // Members of 'unique { ... }', in source order. They are either the value
  // ranges themselves, or the operands of a single list operation that is
  // the only value range.
  static std::vector<const hldb::Any *> uniqueMembers(const hldb::Uniqueness *uq) {
    std::vector<const hldb::Any *> members;
    if (uq->getValueRanges() == nullptr) return members;
    if (uq->getValueRanges()->size() == 1) {
      const hldb::Operation *const list = any_cast<hldb::Operation>(uq->getValueRanges()->front());
      if (list != nullptr) {
        if (list->getOperands() != nullptr) {
          for (const hldb::Any *const m : *list->getOperands()) members.emplace_back(m);
        }
        return members;
      }
    }
    for (const hldb::Any *const m : *uq->getValueRanges()) members.emplace_back(m);
    return members;
  }

  // Members of the group of constraint 'consName' of class 'className'; empty unless the constraint is exactly one
  // 'unique { ... }'.
  static std::vector<const hldb::Any *> groupOf(std::string_view className, std::string_view consName) {
    if (m_unit == nullptr) return {};
    const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(className, m_unit->getClassDefns());
    if (cls == nullptr) return {};
    const hldb::Constraint *const cons = hldb::findByName<hldb::Constraint>(consName, cls->getConstraints());
    if (cons == nullptr || cons->getConstraintItems() == nullptr || cons->getConstraintItems()->size() != 1) return {};
    const hldb::Uniqueness *const uq = any_cast<hldb::Uniqueness>(cons->getConstraintItems()->front());
    return (uq == nullptr) ? std::vector<const hldb::Any *>() : uniqueMembers(uq);
  }

  // The variable 'name' of class 'className' if 'expr' is a reference to it, else nullptr.
  static const hldb::Variable *referencedVariable(const hldb::Any *expr, std::string_view className,
                                                  std::string_view name) {
    const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(className, m_unit->getClassDefns());
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
    if (cls == nullptr || ref == nullptr) return nullptr;
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(name, cls->getVariables());
    return (ref->getActual() == var) ? var : nullptr;
  }
};

TEST_F(UniquenessConstraints0Test, RandAppliesToBothDeclarators) {
  const hldb::ClassDefn *const a = findClassA();
  ASSERT_NE(a, nullptr) << "class 'a' not found";
  ASSERT_NE(a->getVariables(), nullptr);
  EXPECT_EQ(a->getVariables()->size(), 2u) << "'rand int b1, b2;' declares two variables";

  for (std::string_view name : {"b1", "b2"}) {
    const hldb::Variable *const v = findVariable(name);
    ASSERT_NE(v, nullptr) << "'" << name << "' not found";
    EXPECT_EQ(v->getRandType(), vpiRand) << "'rand' applies to " << name << " (not randc: Sec 18.5.4)";
    EXPECT_EQ(v->getExpr(), nullptr) << name << " has no initializer";
    const hldb::RefTypespec *const rt = v->getTypespec();
    ASSERT_NE(rt, nullptr);
    ASSERT_NE(rt->getActual(), nullptr);
    ASSERT_EQ(rt->getActual()->getAnyType(), hldb::AnyType::IntTypespec) << name << " is 'int'";
    EXPECT_TRUE(rt->getActual<hldb::IntTypespec>()->getSigned());
  }
}

TEST_F(UniquenessConstraints0Test, ThreeConstraintsInSourceOrder) {
  const hldb::ClassDefn *const a = findClassA();
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getConstraints(), nullptr);
  ASSERT_EQ(a->getConstraints()->size(), 3u);
  EXPECT_EQ(a->getConstraints()->at(0)->getName(), "c1");
  EXPECT_EQ(a->getConstraints()->at(1)->getName(), "c2");
  EXPECT_EQ(a->getConstraints()->at(2)->getName(), "c3");
}

TEST_F(UniquenessConstraints0Test, SetMembershipConstraints) {
  expectInside3And10("c1", "b1");
  expectInside3And10("c2", "b2");
}

TEST_F(UniquenessConstraints0Test, UniqueGroupIsB1AndB2) {
  const hldb::ClassDefn *const a = findClassA();
  ASSERT_NE(a, nullptr);
  const hldb::Constraint *const c3 = hldb::findByName<hldb::Constraint>("c3", a->getConstraints());
  ASSERT_NE(c3, nullptr) << "constraint 'c3' not found";
  EXPECT_FALSE(c3->getPure());
  ASSERT_NE(c3->getConstraintItems(), nullptr);
  ASSERT_EQ(c3->getConstraintItems()->size(), 1u) << "single item: unique {b1, b2}";
  const hldb::Any *const item = c3->getConstraintItems()->front();
  ASSERT_NE(item, nullptr);
  ASSERT_EQ(item->getAnyType(), hldb::AnyType::Uniqueness) << "'unique {...}' is a uniqueness constraint";

  const hldb::Uniqueness *const uq = any_cast<hldb::Uniqueness>(item);
  ASSERT_NE(uq->getValueRanges(), nullptr);
  const std::vector<const hldb::Any *> members = uniqueMembers(uq);
  ASSERT_EQ(members.size(), 2u) << "group has 2 members, so the constraint has effect";
  const hldb::RefObj *const m0 = any_cast<hldb::RefObj>(members[0]);
  const hldb::RefObj *const m1 = any_cast<hldb::RefObj>(members[1]);
  ASSERT_NE(m0, nullptr);
  ASSERT_NE(m1, nullptr);
  EXPECT_EQ(m0->getName(), "b1");
  EXPECT_EQ(m1->getName(), "b2");
  EXPECT_EQ(m0->getActual(), findVariable("b1")) << "'b1' binds to a::b1";
  EXPECT_EQ(m1->getActual(), findVariable("b2")) << "'b2' binds to a::b2";
}

TEST_F(UniquenessConstraints0Test, ConstraintsShouldBeEnabledByDefaultButAreNot) {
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

// IEEE 1800-2023 Sec 18.5.4, the example 'unique {b, a[2:3], excluded}'. An item can be "An unpacked array variable
// whose leaf element type is integral or real, or a slice of such an unpacked array variable".
TEST_F(UniquenessConstraints0Test, GroupWithArraySlice) {
  const std::vector<const hldb::Any *> members = groupOf("unique_slice", "u");
  ASSERT_EQ(members.size(), 3u);
  EXPECT_NE(referencedVariable(members[0], "unique_slice", "b"), nullptr);
  EXPECT_NE(referencedVariable(members[2], "unique_slice", "excluded"), nullptr);

  const hldb::PartSelect *const slice = any_cast<hldb::PartSelect>(members[1]);
  ASSERT_NE(slice, nullptr) << "a[2:3] is a slice, not the whole array";
  const hldb::Variable *const a = referencedVariable(slice->getPrefix(), "unique_slice", "a");
  ASSERT_NE(a, nullptr) << "the slice is of unique_slice::a";
  ASSERT_NE(a->getTypespec(), nullptr);
  EXPECT_NE(a->getTypespec()->getActual<hldb::ArrayTypespec>(), nullptr);
  ASSERT_NE(slice->getRange(), nullptr);
  const hldb::Constant *const left = slice->getRange()->getLeftExpr<hldb::Constant>();
  const hldb::Constant *const right = slice->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(left->getDecompile(), "2");
  EXPECT_EQ(right->getDecompile(), "3");

  const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>("unique_slice", m_unit->getClassDefns());
  ASSERT_NE(cls, nullptr);
  const hldb::Constraint *const exclusion = hldb::findByName<hldb::Constraint>("exclusion", cls->getConstraints());
  ASSERT_NE(exclusion, nullptr);
  ASSERT_NE(exclusion->getConstraintItems(), nullptr);
  ASSERT_EQ(exclusion->getConstraintItems()->size(), 1u);
  const hldb::Operation *const equal = any_cast<hldb::Operation>(exclusion->getConstraintItems()->front());
  ASSERT_NE(equal, nullptr) << "excluded == 5";
  EXPECT_EQ(equal->getOpType(), vpiEqOp);
  ASSERT_NE(equal->getOperands(), nullptr);
  ASSERT_EQ(equal->getOperands()->size(), 2u);
  EXPECT_NE(referencedVariable(equal->getOperands()->at(0), "unique_slice", "excluded"), nullptr);
}

// IEEE 1800-2023 Sec 18.5.4: "A singular variable of integral or real type".
TEST_F(UniquenessConstraints0Test, GroupOfRealVariables) {
  const std::vector<const hldb::Any *> members = groupOf("unique_types", "c_real");
  ASSERT_EQ(members.size(), 2u);
  const hldb::Variable *const r1 = referencedVariable(members[0], "unique_types", "r1");
  const hldb::Variable *const r2 = referencedVariable(members[1], "unique_types", "r2");
  ASSERT_NE(r1, nullptr);
  ASSERT_NE(r2, nullptr);
  for (const hldb::Variable *const r : {r1, r2}) {
    EXPECT_EQ(r->getRandType(), vpiRand);
    ASSERT_NE(r->getTypespec(), nullptr);
    EXPECT_NE(r->getTypespec()->getActual<hldb::RealTypespec>(), nullptr);
  }
}

// IEEE 1800-2023 Sec 18.5.4: "A leaf element of an unpacked array is found by descending through the array until an
// element is reached that is not of unpacked array type." So 'rand int m[2][3]' gives a group of six int members.
TEST_F(UniquenessConstraints0Test, GroupOfWholeMultidimensionalArray) {
  const std::vector<const hldb::Any *> members = groupOf("unique_types", "c_array");
  ASSERT_EQ(members.size(), 1u);
  const hldb::Variable *const m = referencedVariable(members[0], "unique_types", "m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const outer = m->getTypespec()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getElemTypespec(), nullptr);
  const hldb::ArrayTypespec *const inner = outer->getElemTypespec()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(inner, nullptr);
  ASSERT_NE(inner->getElemTypespec(), nullptr);
  EXPECT_NE(inner->getElemTypespec()->getActual<hldb::IntTypespec>(), nullptr) << "the leaf elements are int";
}

// IEEE 1800-2023 Sec 18.5.4: "If the group of variables so specified contains fewer than two members, the constraint
// shall have no effect and shall not cause a constraint contradiction." The code is legal and the constraint stays in
// the model; that it has no effect can only be seen at run time.
TEST_F(UniquenessConstraints0Test, GroupWithOneMember) {
  const std::vector<const hldb::Any *> one = groupOf("unique_few", "c_one");
  ASSERT_EQ(one.size(), 1u);
  EXPECT_NE(referencedVariable(one[0], "unique_few", "x"), nullptr);
  const std::vector<const hldb::Any *> element = groupOf("unique_few", "c_one_element");
  ASSERT_EQ(element.size(), 1u);
  EXPECT_NE(referencedVariable(element[0], "unique_few", "one"), nullptr) << "rand int one[1]";
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
