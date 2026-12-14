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

// Tests for the IEEE 1800-2023 Clause 8 (Classes) error scenarios catalogued
// in sv_error_catalog_Latest.xlsx (rows 198, 201, 203, 207, 215, 219, 220, 230, 236, 239).
//
// Scope: this file asserts ONLY that the diagnostic each catalog row requires
// is emitted. It makes no assertion about the shape of the compiled model.
// Exactly one TEST_F per catalog row, named Row<N>_... after that row and
// carrying a "catalog row N | clause | category" comment; that is the link
// between the workbook and this file.
//
// One fixture, 8--error_rules.sv, holds every scenario, so no test here may
// assert an error count -- the container totals are meaningless per scenario.
// Every assertion goes through the hlc::Test base class's findEvent()
// overloads, which locate a diagnostic by event type plus the object
// it names and/or its line:column.
//
// Two shapes of test appear below, per .claude/davtests.md:
//   (a) HLC already diagnoses the violation -- assert it live.
//   (b) HLC does not diagnose it yet -- the assertion the standard requires is
//       written out in full, with GTEST_SKIP() as the first statement citing
//       the clause. No test asserts the ABSENCE of a diagnostic, which would
//       lock the gap in.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture),
// recorded so the skip messages have context:
//   - row 198 is diagnosed: CompIllegalTimingControlInFunction fires at
//     21:5 naming "new". This is the one Clause 8 row already wired.
//   - row 207 is rejected by the GRAMMAR, not by a semantic check: HLC accepts
//     super.new only as the first statement of a constructor, so the misplaced
//     call on line 57 is a syntax error. A control fixture with super.new
//     correctly placed first parses cleanly, which is what makes this
//     positional enforcement rather than a missing production.
//   - rows 201, 203, 215, 230 and 239 produce no diagnostic naming the rule.
//     Row 230 does raise an unrelated "Failed to bind new" warning plus a
//     Linter null-actual error at 82:15; that is a binding gap for the new
//     call itself, not the abstract-class rule, so it is not asserted here.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Chapter8ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 198: a constructor may not block (8.7) -----------------------------

TEST_F(Chapter8ErrorRulesTest, Row198_TimingControlInConstructorIsRejected) {
  // catalog row 198 | 8.7 | COMP
  // "The class constructor new is defined as a function with no return type
  // and, like any other function, it shall be nonblocking." 13.4(a) spells out
  // what that forbids: a function shall not contain any time-controlling
  // statement. The #10 is on line 21 of 8--error_rules.sv.
  EXPECT_NE(findEvent(EventType::CompIllegalTimingControlInFunction, "new", 21, 5), nullptr)
      << "a delay control inside a constructor is illegal (IEEE 1800-2023 8.7, 13.4)";
  // The model check reports the same rule: a function body cannot hold a
  // delay control statement.
  EXPECT_NE(findEvent(EventType::IllegalPropertyValue, 21, 5), nullptr)
      << "a delay control is not a legal statement of a function (IEEE 1800-2023 13.4)";
}

// --- row 201: static methods cannot touch non-static members (8.10) ---------

TEST_F(Chapter8ErrorRulesTest, Row201_NonStaticAccessFromStaticMethodIsRejected) {
  // catalog row 201 | 8.10 | COMP
  // "A static method has no access to non-static members ... but it can
  // directly access static class properties or call static methods of the same
  // class. Access to non-static members or to the special this handle within
  // the body of a static method is illegal and results in a compiler error."
  // Two violations in r201_c: the bare property on line 32, this on line 33.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 8.10 makes a reference to a non-static "
                  "class property, and any use of 'this', illegal inside a static method";
  EXPECT_NE(findEvent(EventType::CompIllegalNonstaticAccess, "nonstat", 32, 5), nullptr)
      << "a static method cannot access a non-static property (IEEE 1800-2023 8.10)";
  EXPECT_NE(findEvent(EventType::CompIllegalNonstaticAccess, "nonstat", 33, 5), nullptr)
      << "'this' is not available inside a static method (IEEE 1800-2023 8.10)";
}

// --- row 203: 'this' outside a class context (8.11) -------------------------

TEST_F(Chapter8ErrorRulesTest, Row203_ThisOutsideAClassIsRejected) {
  // catalog row 203 | 8.11 | COMP
  // "The this keyword shall only be used as type(this) or within non-static
  // class methods, constraints, inlined constraint methods, or covergroups
  // embedded within classes; otherwise an error shall be issued." The initial
  // block of r203_m on line 43 is module scope, none of those.
  EXPECT_NE(findEvent(EventType::CompIllegalThis, "r203_m", 43, 15), nullptr)
      << "'this' cannot be used outside a class context (IEEE 1800-2023 8.11)";
}

// --- row 207: super.new must come first (8.15) ------------------------------

TEST_F(Chapter8ErrorRulesTest, Row207_SuperNewMustBeTheFirstStatement) {
  // catalog row 207 | 8.15 | COMP
  // "super.new shall be the first statement executed in the constructor."
  // r207_b assigns x before calling it, on line 57.
  //
  // HLC enforces this in the grammar rather than semantically: super.new is a
  // production of its own that is only accepted at the head of a constructor
  // body, so the misplaced call is a syntax error. That was verified against a
  // control fixture in which super.new IS first -- it parses cleanly -- so the
  // rejection is positional, not a missing production. The rule is therefore
  // already honoured, and the catalog's CompMisplacedSuperNew code appears
  // to be unnecessary; recorded here rather than acted on.
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 57, 10), nullptr)
      << "super.new must be the first statement of the constructor (IEEE 1800-2023 8.15)";
}

// --- row 215: extends-specifier args and super.new are exclusive (8.17) -----

TEST_F(Chapter8ErrorRulesTest, Row215_SuperNewWithArgumentsInExtendsIsRejected) {
  // catalog row 215 | 8.17 | COMP
  // "If the superclass constructor arguments are specified in the extends
  // specifier, then the subclass constructor shall not contain a super.new()
  // call." r215_ether names them both ways: (5) in the extends specifier on
  // line 68 and super.new(5) on line 70.
  //
  // Note the contrast with row 207: this super.new IS the first statement of
  // its constructor, so the grammar accepts it and nothing else objects.
  //
  // The trigger is the argument list on the extends specifier, nothing else --
  // with a bare "extends Packet", super.new is the legal and often required way
  // to pass the superclass arguments, so it must stay silent there. Reported at
  // the whole super.new(...) expression, i.e. at the `super` token.
  EXPECT_NE(findEvent(EventType::CompIllegalSuperNew, "r215_ether", 70, 5), nullptr)
      << "super.new is illegal when the extends specifier already supplies the arguments "
         "(IEEE 1800-2023 8.17)";
}

// --- row 230: abstract classes cannot be constructed (8.21) -----------------

TEST_F(Chapter8ErrorRulesTest, Row230_AbstractClassCannotBeConstructedDirectly) {
  // catalog row 230 | 8.21 | COMP
  // "An abstract class ... shall not be directly instantiated. Its constructor
  // can only be called ... by the chaining of constructor calls originating in
  // an extended non-abstract object." r230_base is declared virtual on line 78
  // and constructed directly on line 82.
  //
  // HLC does emit two diagnostics at 82:15 -- a CP5851 "Failed to bind new"
  // warning and a Linter null-actual error -- but both are about the unbound
  // new call, not about the class being abstract, and they fire for
  // non-abstract classes too. Neither is asserted here.
  EXPECT_NE(findEvent(EventType::CompIllegalConstruction, "r230_base", 82, 15), nullptr)
      << "an object of an abstract class cannot be constructed (IEEE 1800-2023 8.21)";
}

// --- row 236: nested class has no implicit access to the outer class (8.23)

TEST_F(Chapter8ErrorRulesTest, Row236_NestedClassCannotImplicitlyAccessOuterNonStaticMember) {
  // catalog row 236 | 8.23 | COMP
  // "A nested class shall not have implicit access to non-static properties
  // and methods of the containing class ... there is no implicit this handle
  // to the outer class." r236_inner::innerMethod() references r236_outer's
  // 'outerProp' unqualified, on line 94, with no enclosing-instance handle
  // available.
  EXPECT_NE(findEvent(EventType::CompIllegalNonstaticAccess, "outerProp", 94, 7), nullptr)
      << "a nested class has no implicit access to a non-static outer-class member "
         "(IEEE 1800-2023 8.23)";
}

// --- row 219: a global constant is assigned only in its declaration (8.19) ---

TEST_F(Chapter8ErrorRulesTest, Row219_GlobalConstantCannotBeAssigned) {
  // catalog row 219 | 8.19 | COMP
  // "Global constant class properties include an initial value as part of
  // their declaration. ... they cannot be assigned a value anywhere other
  // than in the declaration." r219_gc is declared with '= 5' and assigned in
  // the constructor on line 108: the constructor is no exception.
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r219_gc", 108, 5), nullptr)
      << "a global constant cannot be assigned outside its declaration (IEEE 1800-2023 8.19)";
}

// --- row 220: an instance constant is assigned once, in its constructor (8.19) ---

TEST_F(Chapter8ErrorRulesTest, Row220_InstanceConstantAssignedOnceInItsConstructor) {
  // catalog row 220 | 8.19 | COMP
  // "Instance constants do not include an initial value in their declaration
  // ... the assignment can only be done once in the corresponding class
  // constructor." r220_ic is declared without a value. Its first assignment
  // in r219_c's constructor (line 109) is legal; these three are not:
  //   - line 110: a second assignment in the constructor;
  //   - line 113: an assignment in another method, set();
  //   - line 119: an assignment in the constructor of the derived class
  //     r220_d, which is not the constructor of the class declaring r220_ic.
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_ic", 110, 5), nullptr)
      << "an instance constant is assigned only once in the constructor (IEEE 1800-2023 8.19)";
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_ic", 113, 5), nullptr)
      << "an instance constant is assigned only in the constructor (IEEE 1800-2023 8.19)";
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_ic", 119, 5), nullptr)
      << "an instance constant is assigned only in its own class's constructor (IEEE 1800-2023 8.19)";
  // In r220_e's constructor:
  //   - line 127: r220_peer.r220_jc is the constant of another object, which
  //     its own constructor already initialized;
  //   - line 129: 'repeat (2) r220_kc = v;' assigns r220_kc twice.
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_jc", 127, 5), nullptr)
      << "the constructor assigns only the constants of the object it constructs (IEEE 1800-2023 8.19)";
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_kc", 129, 16), nullptr)
      << "an instance constant is assigned only once (IEEE 1800-2023 8.19)";
}

TEST_F(Chapter8ErrorRulesTest, Row220_ElementsAndRunsOfAnInstanceConstant) {
  // catalog row 220 | 8.19 | COMP
  // In r220_f's constructor, each of these assigns a constant a second time,
  // or a global constant at all:
  //   - line 144: r220_ia[0] again, after line 143;
  //   - line 146: an element of r220_ib, after the whole of it on line 145;
  //   - line 147: an element of the global constant r219_ga;
  //   - line 149: r220_lc, which line 148 may already have assigned on the
  //     same run (only one branch of an if-else is exclusive of the other).
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_ia", 144, 5), nullptr)
      << "an element of an instance constant is assigned only once (IEEE 1800-2023 8.19)";
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_ib", 146, 5), nullptr)
      << "an element of an instance constant already assigned whole is a second assignment (IEEE 1800-2023 8.19)";
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r219_ga", 147, 5), nullptr)
      << "an element of a global constant cannot be assigned (IEEE 1800-2023 8.19)";
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, "r220_lc", 149, 5), nullptr)
      << "an instance constant assigned on the same run twice is assigned more than once (IEEE 1800-2023 8.19)";
}

// --- row 239: out-of-block declarations follow the class (8.24) -------------

TEST_F(Chapter8ErrorRulesTest, Row239_OutOfBlockDeclarationMustFollowTheClass) {
  // catalog row 239 | 8.24 | COMP
  // "The out-of-block declaration shall be declared in the same scope as the
  // class declaration and shall follow the class declaration." The body of
  // r239_c::f on line 160 precedes class r239_c, which starts on line 162.
  EXPECT_NE(findEvent(EventType::CompMisplacedExternDeclaration, "f", 160, 10), nullptr)
      << "an out-of-block declaration must follow its class (IEEE 1800-2023 8.24)";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
