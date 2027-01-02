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
// SV source under test: tests/Google/chapter-18/18.5.11--static-constraint-blocks_0.sv
// (tag 18.5.11 is the IEEE 1800-2017 number; the same clause is 18.5.10
// "Static constraint blocks" in IEEE 1800-2023, which is the text used here)
//
//   class a;
//       rand int b;
//
//       static constraint c1 { b == 5; }
//   endclass
//
// ---------------------------------------------------------------------------
// WHAT WE HAVE TO CHECK (derived from the SV text + IEEE 1800-2023 only):
//   1. The file is legal (Syntax 18-9:
//      "[ static ] constraint constraint_identifier constraint_block",
//      no dynamic_override_specifiers used) -> no fatal/syntax/error.
//   2. Class 'a' exists; it declares exactly one variable b which is
//      'rand int' -> vpiRandType == vpiRand, int typespec.
//   3. Class 'a' has exactly one constraint 'c1':
//        - parent is class 'a' (37.34 vpiParent),
//        - it is STATIC: 37.34 detail 1 says "vpiAutomatic == 0 implies the
//          constraint was declared static", so getAutomatic() must be false.
//          This is THE corner of this file.
//        - active by default (18.9 "All constraints are initially active"),
//        - in-body, so vpiAccessType is 0 (37.34 detail 3), not virtual,
//          not pure.
//   4. c1 has one item, the hard equality "b == 5": vpiEqOp, not soft,
//      left operand binds to variable b, right operand is the literal 5.
//
// CHECKED (TEST_F below):
//   - items 1 to 4 above.
//   - the classes after 'a': static on both the prototype and the external
//     block or on neither, and a static pure constraint with its override.
//
// NOT CHECKED (and why):
//   - "calls to constraint_mode() shall affect all instances of the
//     specified constraint in all objects" -- that is run-time behavior and
//     this file has no object and no constraint_mode() call (see
//     static-constraint-blocks_1 for the run-time variant).
//   - static on only one of the two: that is illegal code, see
//     18.5.1--explicit-external-constraint_1.
// ---------------------------------------------------------------------------

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace {
hldb::AnyType typespecKind(const hldb::Variable *var) {
  const hldb::RefTypespec *const ref = var->getTypespec();
  if ((ref == nullptr) || (ref->getActual() == nullptr)) return hldb::AnyType::Any;
  return ref->getActual()->getAnyType();
}

// Checks that 'item' is the relation "<var> <opType> <literal>" with the given soft flag.
void expectRelationOnLiteral(const hldb::Any *item, int32_t opType, const hldb::Variable *var, std::string_view literal,
                             bool soft) {
  const hldb::Operation *const op = any_cast<hldb::Operation>(item);
  ASSERT_NE(op, nullptr) << "constraint item should be an Operation";
  EXPECT_EQ(op->getOpType(), opType);
  EXPECT_EQ(op->getSoft(), soft) << "soft flag (37.38 vpiSoft)";
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(op->getOperands()->at(0));
  ASSERT_NE(ref, nullptr) << "left operand should reference '" << var->getName() << "'";
  EXPECT_EQ(ref->getName(), var->getName());
  EXPECT_EQ(ref->getActual(), static_cast<const hldb::Any *>(var))
      << "'" << ref->getName() << "' binds to the variable";
  const hldb::Constant *const value = any_cast<hldb::Constant>(op->getOperands()->at(1));
  ASSERT_NE(value, nullptr) << "right operand should be the literal " << literal;
  EXPECT_EQ(value->getDecompile(), literal);
}
}  // namespace

namespace hlc {
class StaticConstraintBlocks0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.11--static-constraint-blocks_0.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  const hldb::ClassDefn *getClassA() const {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  }

  static const hldb::Constraint *findConstraint(std::string_view className, std::string_view name) {
    if (m_unit == nullptr) return nullptr;
    const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(className, m_unit->getClassDefns());
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Constraint>(name, cls->getConstraints());
  }

  // Checks that the only item of 'constraint' is 'x != <literal>' on the variable x of class 'className'.
  static void expectXNot(const hldb::Constraint *constraint, std::string_view className, std::string_view literal) {
    const hldb::ClassDefn *const cls = hldb::findByDefName<hldb::ClassDefn>(className, m_unit->getClassDefns());
    ASSERT_NE(cls, nullptr);
    const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", cls->getVariables());
    ASSERT_NE(x, nullptr);
    ASSERT_NE(constraint->getConstraintItems(), nullptr);
    ASSERT_EQ(constraint->getConstraintItems()->size(), 1u);
    expectRelationOnLiteral(constraint->getConstraintItems()->at(0), vpiNeqOp, x, literal, false);
  }
};

// Check 1: legal file.
TEST_F(StaticConstraintBlocks0Test, CompilerReportsNoErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0) << "'static constraint' is legal per IEEE 1800-2023 Sec 18.5.10 Syntax 18-9";
}

// Check 2: class 'a' with 'rand int b'.
TEST_F(StaticConstraintBlocks0Test, ClassAHasRandIntB) {
  const hldb::ClassDefn *const cls = getClassA();
  ASSERT_NE(cls, nullptr) << "class 'a' not found";
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u);
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", cls->getVariables());
  ASSERT_NE(b, nullptr) << "variable 'b' not found";
  EXPECT_EQ(b->getRandType(), vpiRand);
  EXPECT_EQ(typespecKind(b), hldb::AnyType::IntTypespec);
}

// Check 3: c1 is the only constraint and it is static (vpiAutomatic == 0).
TEST_F(StaticConstraintBlocks0Test, C1IsStaticConstraint) {
  const hldb::ClassDefn *const cls = getClassA();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getConstraints(), nullptr);
  ASSERT_EQ(cls->getConstraints()->size(), 1u);
  const hldb::Constraint *const c1 = cls->getConstraints()->at(0);
  EXPECT_EQ(c1->getName(), "c1");
  EXPECT_EQ(c1->getParent(), static_cast<const hldb::Any *>(cls));
  EXPECT_FALSE(c1->getAutomatic()) << "c1 is declared 'static': IEEE 1800-2023 Sec 37.34 detail 1 says "
                                      "vpiAutomatic == 0 implies the constraint was declared static";
  EXPECT_TRUE(c1->getIsConstraintEnabled()) << "constraints are initially active (18.9)";
  EXPECT_EQ(c1->getAccessType(), 0) << "declared in-body, not extern";
  EXPECT_FALSE(c1->getVirtual());
  EXPECT_FALSE(c1->getPure());
}

// Check 4: c1 is the hard equality "b == 5".
TEST_F(StaticConstraintBlocks0Test, C1IsBEqualsFive) {
  const hldb::ClassDefn *const cls = getClassA();
  ASSERT_NE(cls, nullptr);
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", cls->getVariables());
  ASSERT_NE(b, nullptr);
  const hldb::Constraint *const c1 = hldb::findByName<hldb::Constraint>("c1", cls->getConstraints());
  ASSERT_NE(c1, nullptr);
  ASSERT_NE(c1->getConstraintItems(), nullptr);
  ASSERT_EQ(c1->getConstraintItems()->size(), 1u);
  expectRelationOnLiteral(c1->getConstraintItems()->at(0), vpiEqOp, b, "5", false);
}
// IEEE 1800-2023 Sec 18.5.10: "When a constraint is declared using a constraint prototype and an external constraint
// block, the static keyword shall be applied to both the constraint prototype and the external constraint block, or to
// neither." Sec 37.34 detail 1: vpiAutomatic is false for a static constraint.
TEST_F(StaticConstraintBlocks0Test, StaticPrototypeAndExternalBlock) {
  const hldb::Constraint *const implicitForm = findConstraint("static_forms", "c_implicit");
  ASSERT_NE(implicitForm, nullptr);
  EXPECT_TRUE(implicitForm->getPrototype());
  EXPECT_FALSE(implicitForm->getExtern());
  EXPECT_FALSE(implicitForm->getAutomatic()) << "static";
  expectXNot(implicitForm, "static_forms", "1");

  const hldb::Constraint *const explicitForm = findConstraint("static_forms", "c_explicit");
  ASSERT_NE(explicitForm, nullptr);
  EXPECT_TRUE(explicitForm->getPrototype());
  EXPECT_TRUE(explicitForm->getExtern());
  EXPECT_FALSE(explicitForm->getAutomatic()) << "static";
  expectXNot(explicitForm, "static_forms", "2");

  const hldb::Constraint *const neither = findConstraint("static_forms", "c_neither");
  ASSERT_NE(neither, nullptr);
  EXPECT_TRUE(neither->getPrototype());
  EXPECT_TRUE(neither->getExtern());
  EXPECT_TRUE(neither->getAutomatic()) << "not static";
  expectXNot(neither, "static_forms", "3");
}

// IEEE 1800-2023 Sec 18.5.10: "a pure constraint may be qualified static but any overriding constraint shall match the
// pure constraint's qualification or absence thereof."
TEST_F(StaticConstraintBlocks0Test, StaticPureConstraintAndOverride) {
  const hldb::Constraint *const pureStatic = findConstraint("static_base", "c_static");
  ASSERT_NE(pureStatic, nullptr);
  EXPECT_TRUE(pureStatic->getPure());
  EXPECT_FALSE(pureStatic->getAutomatic()) << "static";
  const hldb::Constraint *const purePlain = findConstraint("static_base", "c_plain");
  ASSERT_NE(purePlain, nullptr);
  EXPECT_TRUE(purePlain->getPure());
  EXPECT_TRUE(purePlain->getAutomatic()) << "not static";

  const hldb::Constraint *const overrideStatic = findConstraint("static_derived", "c_static");
  ASSERT_NE(overrideStatic, nullptr);
  EXPECT_FALSE(overrideStatic->getPure());
  EXPECT_FALSE(overrideStatic->getAutomatic()) << "static";
  expectXNot(overrideStatic, "static_base", "4");
  const hldb::Constraint *const overridePlain = findConstraint("static_derived", "c_plain");
  ASSERT_NE(overridePlain, nullptr);
  EXPECT_FALSE(overridePlain->getPure());
  EXPECT_TRUE(overridePlain->getAutomatic()) << "not static";
  expectXNot(overridePlain, "static_base", "5");
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
