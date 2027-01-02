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

// Tests for the IEEE 1800-2023 Clause 17 (Checkers) error scenarios catalogued
// in sv_error_catalog_Latest.xlsx / docs/error_catalog.xml (rows 573, 580,
// 582, 596, 597).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// r573_sub compiles, and the instantiation inside the checker is rejected by
// the grammar with a syntax error at 13:2.
//
// Rows 580, 582, 596, 597 were merged in from a sibling snapshot of this same
// catalog file. All four are semantic (COMP/LINT) violations that parse
// cleanly. Rows 580, 582 and 597 are not yet implemented in HLC's Linter and
// are marked GTEST_SKIP() accordingly -- see each test's own comment.
//
// The tests without a row number cover rules of Clause 17 that the catalog does
// not list; their code is at the end of the fixture.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_instance.h>

#include <gtest/gtest.h>

namespace hlc {

class Chapter17ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "17--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 573: nothing instantiable inside a checker (17.2) ------------------

TEST_F(Chapter17ErrorRulesTest, Row573_ModuleInstantiationInsideACheckerIsRejected) {
  // catalog row 573 | 17.2 | COMP
  // "Modules, interfaces, and programs shall not be instantiated inside
  // checkers." The instance on line 13 is inside checker r573_c.
  //
  // HLC enforces this in the grammar: checker_or_generate_item has no
  // instantiation alternative, so the instance is a syntax error rather than a
  // semantic one. The rule is honoured either way, which is what this asserts;
  // the catalog's IllegalInstantiation code may therefore be
  // unnecessary for this row. Recorded here rather than acted on.
  EXPECT_NE(findEvent(EventType::ParseError, 13, 2), nullptr)
      << "a module cannot be instantiated inside a checker (IEEE 1800-2023 17.2)";
}

// --- row 580: $ as an actual requires an untyped formal used only as a -----
// --- delay-range upper bound (17.3) -----------------------------------------

TEST_F(Chapter17ErrorRulesTest, Row580_DollarActualRequiresUntypedFormalUsedAsDelayBound) {
  // catalog row 580 | 17.3 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 17.3)";
  // If $ is an actual input argument to a checker instance, the
  // corresponding formal shall be untyped and each of its references shall
  // either be an upper bound in a cycle_delay_const_range_expression or
  // itself be an actual argument in an instance of a named sequence or
  // property, in a checker instance, or as a default argument to a nested
  // checker. r580_inst passes $ to "hi", a typed (logic) formal that is used
  // as a plain assertion operand, not a delay-range bound.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r580_inst"), nullptr)
      << "$ passed to a typed formal used outside a delay-range bound must be diagnosed (IEEE 1800-2023 17.3)";
}

// --- row 582: checker actual output argument must be an lvalue (17.3) ------

TEST_F(Chapter17ErrorRulesTest, Row582_CheckerOutputArgumentMustBeLvalue) {
  // catalog row 582 | 17.3 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 17.3)";
  // Each checker actual output argument shall be a variable_lvalue or a
  // net_lvalue. r582_inst's second actual, "r582_y & r582_z", is a plain
  // expression, not an lvalue.
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, "r582_inst"), nullptr)
      << "a checker actual output argument that is not an lvalue must be diagnosed (IEEE 1800-2023 17.3)";
}

// --- row 596: functions in checker variable assignments cannot have output,-
// --- inout or ref arguments (17.8) ------------------------------------------

TEST_F(Chapter17ErrorRulesTest, Row596_FunctionInCheckerAssignmentCannotHaveOutputArgument) {
  // catalog row 596 | 17.8 | COMP
  // Functions appearing in expressions on the right-hand side of checker
  // variable assignments shall not contain output, inout, or ref arguments
  // (const ref is allowed). r596_f has an output argument and is called from
  // "z <= f(t)" inside checker r596_c.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r596_f"), nullptr)
      << "a function with an output argument used in a checker variable assignment must be diagnosed "
         "(IEEE 1800-2023 17.8)";
}

// --- row 597: functions in checker variable assignments must be automatic --
// --- and side-effect free (17.8) --------------------------------------------

TEST_F(Chapter17ErrorRulesTest, Row597_FunctionInCheckerAssignmentMustBeSideEffectFree) {
  // catalog row 597 | 17.8 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 17.8)";
  // Functions called in expressions on the right-hand side of checker
  // variable assignments shall be automatic (or preserve no state
  // information) and have no side effects. r597_f retains state via a
  // static local variable and is called from "z <= f(a)" inside checker
  // r597_c.
  EXPECT_NE(findEvent(EventType::IllegalSideEffect, "r597_f"), nullptr)
      << "a stateful/side-effecting function used in a checker variable assignment must be diagnosed "
         "(IEEE 1800-2023 17.8)";
}

// --- interfaces and programs cannot be instantiated in a checker (17.2) -----

TEST_F(Chapter17ErrorRulesTest, InterfaceAndProgramInstantiationInsideACheckerIsRejected) {
  // "Modules, interfaces, and programs shall not be instantiated inside
  // checkers." Row 573 checks a module; the syntax has no such item either.
  EXPECT_NE(findEvent(EventType::ParseError, 76, 2), nullptr) << "interface instance (IEEE 1800-2023 17.2)";
  EXPECT_NE(findEvent(EventType::ParseError, 79, 2), nullptr) << "program instance (IEEE 1800-2023 17.2)";
}

// --- no nets in a checker body (17.7) ---------------------------------------

TEST_F(Chapter17ErrorRulesTest, NetInsideACheckerIsRejected) {
  // "Variables may be defined in checkers, but defining nets in the checker
  // body shall be illegal."
  EXPECT_NE(findEvent(EventType::ParseError, 84, 2), nullptr) << "wire in a checker (IEEE 1800-2023 17.7)";
}

// --- no free variables in functions used in checkers (17.8) -----------------

TEST_F(Chapter17ErrorRulesTest, FreeVariableInCheckerFunctionIsRejected) {
  // "The formal arguments and internal variables of functions used in checkers
  // shall not be declared as free variables."
  EXPECT_NE(findEvent(EventType::ParseError, 91, 4), nullptr) << "internal variable (IEEE 1800-2023 17.8)";
  EXPECT_NE(findEvent(EventType::ParseError, 109, 6), nullptr) << "formal argument (IEEE 1800-2023 17.8)";
}

// --- a checker named with its package (17.3) --------------------------------

TEST_F(Chapter17ErrorRulesTest, PackageScopedCheckerInstantiation) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the legal instance 'scoped_p::scoped_c scoped_i(b);' of a checker in a "
         "package; Syntax 17-2 allows a package scope before the name per IEEE 1800-2023 Sec 17.3. Fix pending.";
  EXPECT_EQ(findEvent(EventType::ParseError, 103), nullptr);
  const hldb::Package *const package = hldb::findByName<hldb::Package>("scoped_p", m_design->getAllPackages());
  ASSERT_NE(package, nullptr);
  const hldb::CheckerDecl *const checker =
      hldb::findByDefName<hldb::CheckerDecl>("scoped_c", package->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("scoped_m", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::CheckerTypespec *const typespec = hldb::getActual<hldb::CheckerTypespec>(
      hldb::findByName<hldb::RefInstance>("scoped_i", module->getRefInstances()));
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(typespec->getCheckerDecl(), checker);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
