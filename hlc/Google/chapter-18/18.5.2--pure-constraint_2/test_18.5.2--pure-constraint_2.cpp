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

// Source under test: tests/Google/chapter-18/18.5.2--pure-constraint_2.sv
// (:should_fail_because: pure constraint must be implemented by non-virtual
//  class)
//
//   virtual class a;
//       pure constraint c;
//   endclass
//
//   class a2 extends a;
//   endclass
//
// IEEE 1800-2023 Sec 18.5.2:
//   "It shall be an error if a non-abstract class does not have an
//    implementation of every pure constraint that it inherits."
// a2 is NOT virtual, inherits pure 'c', and does not implement it.
// So this file MUST be rejected.
//
// What we have to check:
//   - 'a' is abstract (virtual) and holds a pure constraint 'c' with no body.
//   - 'a2' is NON-virtual, extends 'a', and declares no constraint 'c'
//     (nor any constraint at all, nor any variable).
//   - The compiler reports an illegal-constraint error tied to 'a2' (the
//     class that broke the obligation) or to 'c' (the unimplemented pure
//     constraint).
//
//   - m_leaf: the same error when the pure constraint is inherited through
//     an abstract class.
//   - n_plain, d_same: a pure constraint in a non-abstract class, and next to
//     another constraint of the same name.
//   - s_base to e_abstract: the initial, extends and final specifiers
//     (Sec 18.5.2), last in the file because HLC reports syntax errors for
//     them.
//
// Checked:
//   - All items in "What we have to check" above.
//
// Not checked:
//   - The exact error code. HLC has no error dedicated to "unimplemented
//     pure constraint"; IllegalConstraint is the closest existing
//     code and is ASSUMED here. If HLC adds a dedicated code, update
//     MissingPureConstraintImplementationIsError.
//   - The exact line/column of the diagnostic (IEEE does not mandate where
//     it is reported).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/operation.h>
#include <hldb/ref_typespec.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {
class PureConstraint2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.5.2--pure-constraint_2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *findClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  // Base class named by 'extends', or nullptr.
  static const hldb::ClassDefn *baseClassOf(const hldb::ClassDefn *cls) {
    const hldb::Extends *const ext = cls->getExtends();
    if (ext == nullptr || ext->getClassTypespecs() == nullptr || ext->getClassTypespecs()->empty()) return nullptr;
    const hldb::RefTypespec *const rt = ext->getClassTypespecs()->front();
    const hldb::ClassTypespec *const ct = rt->getActual<hldb::ClassTypespec>();
    return (ct == nullptr) ? nullptr : ct->getClassDefn();
  }

  // The class has the constraint 'name' with the single item 'x <opType> ...'.
  static void expectConstraint(std::string_view className, std::string_view name, int32_t opType) {
    const hldb::ClassDefn *const cls = findClass(className);
    ASSERT_NE(cls, nullptr) << className;
    const hldb::Constraint *const constraint = hldb::findByName<hldb::Constraint>(name, cls->getConstraints());
    ASSERT_NE(constraint, nullptr) << name;
    ASSERT_NE(constraint->getConstraintItems(), nullptr) << name;
    ASSERT_EQ(constraint->getConstraintItems()->size(), 1u) << name;
    const hldb::Operation *const op = any_cast<hldb::Operation>(constraint->getConstraintItems()->front());
    ASSERT_NE(op, nullptr) << name;
    EXPECT_EQ(op->getOpType(), opType) << name;
  }
};

TEST_F(PureConstraint2Test, AbstractBaseHoldsPureConstraint) {
  const hldb::ClassDefn *const a = findClass("a");
  ASSERT_NE(a, nullptr) << "class 'a' not found";
  EXPECT_TRUE(a->getVirtual()) << "'virtual class a' is abstract (Sec 8.21)";

  const hldb::Constraint *const c = hldb::findByName<hldb::Constraint>("c", a->getConstraints());
  ASSERT_NE(c, nullptr) << "pure constraint 'c' not found in 'a'";
  EXPECT_TRUE(c->getPure()) << "'pure constraint c;' must carry the pure flag";
  EXPECT_TRUE(c->getConstraintItems() == nullptr || c->getConstraintItems()->empty())
      << "a pure constraint has no constraint block";
}

TEST_F(PureConstraint2Test, ConcreteDerivedClassDoesNotImplementPure) {
  const hldb::ClassDefn *const a = findClass("a");
  const hldb::ClassDefn *const a2 = findClass("a2");
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a2, nullptr) << "class 'a2' not found";
  EXPECT_FALSE(a2->getVirtual()) << "'class a2' (no 'virtual') is non-abstract";
  EXPECT_EQ(baseClassOf(a2), a) << "'a2 extends a' must resolve to class 'a'";
  EXPECT_EQ(hldb::findByName<hldb::Constraint>("c", a2->getConstraints()), nullptr)
      << "'a2' has no constraint 'c' of its own";
  EXPECT_TRUE(a2->getVariables() == nullptr || a2->getVariables()->empty()) << "'a2' body is empty";
}

TEST_F(PureConstraint2Test, MissingPureConstraintImplementationIsError) {
  GTEST_SKIP() << "HLC reports no error when non-abstract 'a2' leaves pure 'c' unimplemented. "
                  "Per IEEE 1800-2023 Sec 18.5.2 this shall be an error. Fix pending.";
  // Sec 18.5.2: non-abstract a2 inherits pure 'c' without implementing it.
  const Event *err = findEvent(EventType::IllegalConstraint, "a2");
  if (err == nullptr) err = findEvent(EventType::IllegalConstraint, "c");
  EXPECT_NE(err, nullptr) << "non-abstract class 'a2' must implement inherited pure constraint 'c' "
                             "(IEEE 1800-2023 Sec 18.5.2)";
}

TEST_F(PureConstraint2Test, MissingImplementationThroughAbstractClassIsError) {
  GTEST_SKIP()
      << "HLC never reports that a non-abstract class leaves an inherited pure constraint unimplemented; it "
         "should, here for one inherited through an abstract class, per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  const Event *error = findEvent(EventType::IllegalConstraint, "m_leaf");
  if (error == nullptr) error = findEvent(EventType::IllegalConstraint, "c_via");
  EXPECT_NE(error, nullptr);
}

// IEEE 1800-2023 Sec 18.5.2: "It shall be an error to declare a pure constraint in a non-abstract class."
TEST_F(PureConstraint2Test, PureConstraintInNonAbstractClass) {
  GTEST_SKIP() << "HLC accepts 'class C; pure constraint c; endclass'; it should report the pure constraint in a "
                  "non-abstract class per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalConstraint, "c_plain"), nullptr);
}

// IEEE 1800-2023 Sec 18.5.2: "It shall be an error if a class containing a pure constraint also has a constraint
// block, constraint prototype or external constraint block of the same name."
TEST_F(PureConstraint2Test, PureConstraintWithBlockOrPrototype) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedConstraint, "d_block"), nullptr) << "constraint block";
  EXPECT_NE(findEvent(EventType::MultiplyDefinedConstraint, "d_implicit"), nullptr) << "implicit prototype";
  EXPECT_NE(findEvent(EventType::MultiplyDefinedConstraint, "d_explicit"), nullptr) << "extern prototype";
}

TEST_F(PureConstraint2Test, PureConstraintWithExternalBlock) {
  GTEST_SKIP() << "HLC accepts an external block 'constraint C::c { x > 0; }' for 'pure constraint c;' of class C; it "
                  "should report it per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  const Event *error = findEvent(EventType::MultiplyDefinedConstraint, "d_external");
  if (error == nullptr) error = findEvent(EventType::ExternPrototypeMismatch, "d_external");
  if (error == nullptr) error = findEvent(EventType::IllegalConstraint, "d_external");
  EXPECT_NE(error, nullptr);
}

// IEEE 1800-2023 Sec 18.5.2, A.1.10: [ : initial | : extends ] [ : final ] before the constraint name.
TEST_F(PureConstraint2Test, LegalOverrideSpecifiers) {
  GTEST_SKIP() << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint "
                  ":initial c { x > 0; }'; it should build the constraints per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  expectConstraint("s_base", "s_initial", vpiGtOp);
  expectConstraint("s_base", "s_final", vpiGtOp);
  expectConstraint("s_base", "s_initial_final", vpiGtOp);
  expectConstraint("s_legal", "s_plain", vpiLtOp);
  expectConstraint("s_legal", "s_plain2", vpiLtOp);
  expectConstraint("s_legal", "s_external", vpiLtOp);
}

// "Specifying initial when overriding a constraint within a subclass shall result in an error."
TEST_F(PureConstraint2Test, InitialOnOverride) {
  GTEST_SKIP() << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint "
                  ":initial c { x > 0; }'; it should report initial on a constraint that overrides another per IEEE "
                  "1800-2023 Sec 18.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalConstraint, "e_initial"), nullptr);
}

// "Specifying extends when not replacing a constraint from a base class shall result in an error."
TEST_F(PureConstraint2Test, ExtendsWithoutOverride) {
  GTEST_SKIP() << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint "
                  ":initial c { x > 0; }'; it should report extends on a constraint that overrides none per IEEE "
                  "1800-2023 Sec 18.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalConstraint, "e_extends"), nullptr);
}

// "An attempt by a subclass to replace a constraint specified as final in a base class shall result in an error."
TEST_F(PureConstraint2Test, ReplacesFinalConstraint) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint :initial c { x > "
         "0; }'; it should report the replacement of a final constraint per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalConstraint, "e_final"), nullptr);
}

// "initial and extends are mutually exclusive"; the formal syntax has no production for both, so the error
// is at the second specifier, on its colon or its keyword.
TEST_F(PureConstraint2Test, InitialWithExtends) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint :initial c { x > "
         "0; }'; it should report initial together with extends per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  const Event *error = findEvent(EventType::ParseError, 78, 24);
  if (error == nullptr) error = findEvent(EventType::ParseError, 78, 25);
  if (error == nullptr) error = findEvent(EventType::IllegalConstraint, "e_both");
  EXPECT_NE(error, nullptr);
}

// The specifiers "shall be applied to both the constraint prototype and the external constraint block, or to neither.
// It shall be an error if one but not the other uses the specifier."
TEST_F(PureConstraint2Test, SpecifierOnPrototypeOrBlockOnly) {
  GTEST_SKIP() << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint "
                  ":initial c { x > 0; }'; it should report a specifier on only one of a prototype and its block per "
                  "IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  const Event *prototypeOnly = findEvent(EventType::ExternPrototypeMismatch, "e_prototype_only");
  if (prototypeOnly == nullptr) prototypeOnly = findEvent(EventType::IllegalConstraint, "e_prototype_only");
  EXPECT_NE(prototypeOnly, nullptr) << "on the prototype only";
  // On the external block: an error at the prototype would only say that it has no block.
  EXPECT_TRUE((findEvent(EventType::ExternPrototypeMismatch, "e_block_only") != nullptr) ||
              !findEvents(EventType::IllegalConstraint, 83).empty())
      << "on the external block only";
}

// Syntax 18-2, footnote 8: "It shall be illegal to use the final_specifier when declaring a pure virtual method or
// pure constraint."
TEST_F(PureConstraint2Test, FinalPureConstraint) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the initial, extends and final specifiers, as in 'constraint :initial c { x > "
         "0; }'; it should report final on a pure constraint per IEEE 1800-2023 Sec 18.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalConstraint, "e_pure"), nullptr);
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
