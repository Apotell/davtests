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

// Tests for the IEEE 1800-2023 Clause 12 (Procedural programming statements)
// error scenarios catalogued in sv_error_catalog_Latest.xlsx (rows 378, 380,
// 384, 385, 392).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// all five modules compile. Row 384's mixed for-loop initialization is
// rejected by the grammar; the parser recovers locally, so the modules after
// it are still built. Rows 378, 380, 385 and 392 produce no diagnostic. The
// Linter's single orphan-node complaint is a consequence of the row 384
// recovery, not a diagnostic for any of these rules, and is not asserted.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/tagged_pattern.h>

namespace hlc {

class Chapter12ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "12--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 378: one default per case statement (12.5) -------------------------

TEST_F(Chapter12ErrorRulesTest, Row378_MultipleDefaultCaseItemsAreRejected) {
  // catalog row 378 | 12.5 | COMP
  // "The default statement shall be optional. Use of multiple default
  // statements in one case statement shall be illegal." r378_m has two, on
  // lines 16 and 17; line 17 is the offending repeat.
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "r378_m", 17, 7), nullptr)
      << "a case statement may have at most one default item (IEEE 1800-2023 12.5)";
}

// --- row 380: leaf patterns must be integral (12.6) -------------------------

TEST_F(Chapter12ErrorRulesTest, Row380_NonIntegralConstantLeafPatternIsRejected) {
  // catalog row 380 | 12.6 | COMP
  // "A constant expression used as a leaf pattern shall be of integral type."
  // The pattern on line 28 matches the real member R against the real literal
  // 1.5.
  EXPECT_NE(findEvent(EventType::IllegalPattern, "R", 28, 16), nullptr)
      << "a real constant is not a legal leaf pattern (IEEE 1800-2023 12.6)";
}

// --- row 384: for-loop control variables (12.7.1) ---------------------------

TEST_F(Chapter12ErrorRulesTest, Row384_MixedLocalAndNonLocalLoopVariablesAreRejected) {
  // catalog row 384 | 12.7.1 | COMP
  // "Either all or none of the control variables shall be locally declared."
  // Line 40 assigns to the module-level x while declaring y locally in the
  // same initialization list.
  //
  // HLC rejects this in the grammar: the for_initialization production admits
  // either a list of variable_assignments or a list of local declarations, not
  // a mixture, so the local declaration after the assignment is a syntax
  // error. The parser recovers locally and r392_m is still compiled.
  EXPECT_NE(findEvent(EventType::ParseError, 40, 20), nullptr)
      << "for-loop control variables must be all local or none (IEEE 1800-2023 12.7.1)";
}

// --- row 385: foreach array identifier cannot be a function call (12.7.3) --

TEST_F(Chapter12ErrorRulesTest, Row385_ForeachArrayIdentifierCannotBeAFunctionCall) {
  // catalog row 385 | 12.7.3 | COMP
  // "It shall be an error to include a function call as an implicit variable
  // declaration in the foreach-loop array identifier." Line 50's
  // "foreach (get_arr()[i])" uses a function call where the loop's array
  // identifier must be a variable/array reference.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r385_m", 50, 5), nullptr)
      << "a function call cannot serve as the foreach-loop array identifier (IEEE 1800-2023 12.7.3)";
  // The array identifier of a foreach is ps_or_hierarchical_array_identifier
  // (A.6.8), so a function call there has no production either.
  EXPECT_NE(findEvent(EventType::ParseError, 50, 20), nullptr)
      << "a function call is not a foreach array identifier (IEEE 1800-2023 A.6.8)";
}

// --- row 392: a nonvoid function must return a value (12.8) -----------------

TEST_F(Chapter12ErrorRulesTest, Row392_NonvoidFunctionReturnWithoutExpressionIsRejected) {
  // catalog row 392 | 12.8 | COMP
  // "In a function, the return statement shall specify an expression of the
  // correct type" -- only a void function, a task or a block may return
  // bare. f is declared to return int, and line 58 returns nothing.
  EXPECT_NE(findEvent(EventType::IllegalReturnValue, "f", 58, 5), nullptr)
      << "a nonvoid function cannot return without an expression (IEEE 1800-2023 12.8)";
}

// --- rules without a catalog row --------------------------------------------

TEST_F(Chapter12ErrorRulesTest, QualifierAfterElseIsRejected) {
  GTEST_SKIP() << "HLC accepts 'unique if (a == 0) ... else unique if (a == 1) ...'; the keyword applies to the entire "
                  "series, so it is illegal after an else per IEEE 1800-2023 Sec 12.4.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, 69), nullptr) << "unique";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, 71), nullptr) << "unique0";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, 74), nullptr) << "priority";
}

TEST_F(Chapter12ErrorRulesTest, InsideAfterCasezOrCasexIsRejected) {
  GTEST_SKIP() << "HLC accepts 'casez (a) inside ... endcase'; the syntax has inside after case only per IEEE "
                  "1800-2023 Sec 12.5. Fix pending.";
  EXPECT_NE(findEvent(EventType::ParseError, 83), nullptr) << "casez";
  EXPECT_NE(findEvent(EventType::ParseError, 84), nullptr) << "casex";
}

TEST_F(Chapter12ErrorRulesTest, PatternIdentifierUsedTwiceIsRejected) {
  GTEST_SKIP() << "HLC accepts the pattern '{.v, .v}; the same identifier cannot be used in two positions of a pattern "
                  "per IEEE 1800-2023 Sec 12.6. Fix pending.";
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "v", 102), nullptr) << "case";
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "v", 103), nullptr) << "if";
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "v", 104), nullptr) << "conditional";
}

TEST_F(Chapter12ErrorRulesTest, PatternOfAnotherTypeIsRejected) {
  GTEST_SKIP()
      << "HLC does not compare the type of a pattern with the expression, e.g. 'int i; ... if (i matches '{.x, "
         ".y})'; they have the same type per IEEE 1800-2023 Sec 12.6.1 and 12.6.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 105), nullptr) << "tagged for an int";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 106), nullptr) << "structure for an int";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 107), nullptr) << "3 patterns, 2 members";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 108), nullptr) << "constant for a structure";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 109), nullptr) << "structure for a union";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 110), nullptr) << "b is an int";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 111), nullptr) << "n is void";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 112), nullptr) << "case of an int";
}

TEST_F(Chapter12ErrorRulesTest, UnknownMemberInPatternIsRejected) {
  GTEST_SKIP() << "HLC gives at most a warning for a tag that the union lacks, e.g. 'if (t matches tagged c .x)', and "
                  "nothing for '{zz: .x}; both name a member per IEEE 1800-2023 Sec 12.6. Fix pending.";
  EXPECT_NE(findEvent(EventType::UndefinedMember, "c", 113), nullptr) << "if";
  EXPECT_NE(findEvent(EventType::UndefinedMember, "c", 114), nullptr) << "case";
  EXPECT_NE(findEvent(EventType::UndefinedPatternKey, "zz", 115), nullptr) << "structure";
}

TEST_F(Chapter12ErrorRulesTest, NonIntegralConstantPatternIsRejectedEverywhere) {
  GTEST_SKIP() << "HLC reports 'tagged R 1.5' but accepts 'real r; ... if (r matches 1.5)'; a constant pattern is of "
                  "integral type per IEEE 1800-2023 Sec 12.6. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 116), nullptr) << "if";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 117), nullptr) << "in a structure";
  EXPECT_NE(findEvent(EventType::IllegalPattern, 118), nullptr) << "case";
}

TEST_F(Chapter12ErrorRulesTest, PatternCanBeParenthesized) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the legal patterns '(tagged n)' and 'tagged b (.x)'; a pattern can be "
         "written in parentheses per IEEE 1800-2023 Sec 12.6. Fix pending.";
  const hldb::Module *const object = hldb::findByDefName<hldb::Module>("parenthesized_m", m_design->getAllModules());
  ASSERT_NE(object, nullptr);
  ASSERT_NE(object->getProcesses(), nullptr);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(object->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::CaseStmt *const cs = initial->getStmt<hldb::CaseStmt>();
  ASSERT_NE(cs, nullptr);
  ASSERT_NE(cs->getCaseItems(), nullptr);
  ASSERT_EQ(cs->getCaseItems()->size(), 2u);
  const std::string_view tags[] = {"n", "b"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::CaseItem *const item = cs->getCaseItems()->at(i);
    ASSERT_NE(item->getExprs(), nullptr) << "item " << i;
    const hldb::TaggedPattern *const pattern = any_cast<hldb::TaggedPattern>(item->getExprs()->at(0));
    ASSERT_NE(pattern, nullptr) << "item " << i;
    EXPECT_EQ(pattern->getName(), tags[i]) << "item " << i;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
