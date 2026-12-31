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

// Tests for 11.3.6--assign_in_expr_inv.sv (tags: 11.3.6)
//   :should_fail_because: blocking assignments within expression must be
//                          enclosed in parentheses
//   module top();
//     int a;
//     int b;
//     int c;
//
//     initial begin
//       a = b = c = 5;
//     end
//
//     endmodule
//
// This file is the deliberate negative case for IEEE 1800-2017 11.3.6:
// "The use of assignment operators in expressions is permitted only in
// certain cases; in these cases, the assignment shall be enclosed in
// parentheses." Chained assignment written *without* the required parens
// ("a = b = c = 5;") is not legal SystemVerilog, unlike its parenthesized
// sibling "a = (b = (c = 5));" tested in 11.3.6--assign_in_expr.sv. So
// unlike most files in this batch, the interesting corner here is not what
// the AST looks like -- it is whether the parser actually rejects the
// construct instead of silently accepting it.
//
// The parser rejects it with a syntax error at the second '=' of the
// statement (line 23, column 7).
//
// Checked:
//   - a syntax error at 23:7, and 0 warnings -- i.e. this is caught at the
//     parser stage, which is exactly where IEEE 11.3.6's parenthesization
//     requirement is a grammar-level rule, not a later semantic check.
//
// Not checked:
//   - what the parser's error recovery leaves behind (the number of
//     errors, whether a "top" module and which parts of its body survive).
//     IEEE 1800-2023 only requires the construct to be rejected; the shape
//     of the recovery is an implementation detail and changes with the
//     grammar (it used to discard the module and leave partial stubs; it
//     now reports the one error and keeps the module).
//
// This test is intentionally NOT a GTEST_SKIP: it is a real, currently
// PASSING assertion that HLC correctly enforces IEEE 11.3.6's
// parenthesization rule (unlike some other constructs in this codebase
// where a `:should_fail_because:` tag does NOT match the compiler's actual
// (0-error) output -- this is the opposite, confirmed-correct case).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/clocking_block.h>
#include <hldb/design.h>
#include <hldb/let_decl.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/sv_vpi_user.h>

namespace hlc {

class AssignInExprInvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "11.3.6--assign_in_expr_inv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- the point of the file: the parenthesization rule is enforced ---------

TEST_F(AssignInExprInvTest, CompilerCorrectlyRejectsUnparenthesizedChainedAssignment) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::ParseError, 23, 7), nullptr)
      << "IEEE 11.3.6 requires 'a = b = c = 5;' (no parens) to be rejected, matching this file's "
         ":should_fail_because: tag";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_warnings, 0);
}

TEST_F(AssignInExprInvTest, ReportsAssignmentUnderAnEdge) {
  GTEST_SKIP()
      << "HLC reports 'always @((a = 2))' but accepts 'always @(posedge (a = 3))'; both should be an error per "
         "IEEE 1800-2023 Sec 11.3.6. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 31), nullptr);
}

// IEEE 1800-2023 Sec 11.3.1, Table 11-1: these operators take integral operands only.
TEST_F(AssignInExprInvTest, ReportsRealOperandOfIntegralOperator) {
  GTEST_SKIP()
      << "HLC accepts a real operand of %, ~, &, |, ^, the shifts, ===, !==, ==? and !=?, e.g. 'real r; ... i = "
         "r % 2;'; each should be an error per IEEE 1800-2023 Sec 11.3.1. Fix pending.";
  for (uint32_t line = 46; line <= 62; ++line) {
    EXPECT_NE(findEvent(EventType::IllegalOperandType, line), nullptr) << "line " << line;
  }
}

// IEEE 1800-2023 Sec 11.2.2: compared aggregates "shall be of equivalent type".
TEST_F(AssignInExprInvTest, ReportsComparisonOfDifferentAggregates) {
  GTEST_SKIP()
      << "HLC accepts 'int a1[4]; shortint a2[4]; ... a1 == a2'; the types are not equivalent, so it should be an "
         "error per IEEE 1800-2023 Sec 11.2.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalOperandType, 63), nullptr) << "int[4] and shortint[4]";
  EXPECT_NE(findEvent(EventType::IllegalOperandType, 64), nullptr) << "two different structures";
}

// IEEE 1800-2023 Sec 11.4.11: "the type of the first expression and second expression shall be equivalent".
TEST_F(AssignInExprInvTest, ReportsConditionalWithDifferentAggregates) {
  GTEST_SKIP() << "HLC accepts 'int a1[4]; shortint a2[4]; ... a1 = i ? a1 : a2;'; the types are not equivalent, so it "
                  "should be an error per IEEE 1800-2023 Sec 11.4.11. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalOperandType, 65), nullptr) << "int[4] and shortint[4]";
  EXPECT_NE(findEvent(EventType::IllegalOperandType, 66), nullptr) << "two different structures";
}

// IEEE 1800-2023 Sec 11.9: "the member expression shall have the corresponding member type".
TEST_F(AssignInExprInvTest, ReportsTaggedMemberOfWrongType) {
  GTEST_SKIP()
      << "HLC accepts 'union tagged { void Invalid; int Valid; } u; int a1[4]; ... u = tagged Valid a1;'; an array "
         "is not an int, so it should be an error per IEEE 1800-2023 Sec 11.9. Fix pending.";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 67), nullptr) << "array for an int member";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 68), nullptr) << "structure for an int member";
}

TEST_F(AssignInExprInvTest, ReportsLetActualThatCannotBeCast) {
  GTEST_SKIP() << "HLC accepts 'let typed(logic [3:0] x) = x; struct { int x; } s; ... i = typed(s);'; s is not cast "
                  "compatible with logic [3:0], so it should be an error per IEEE 1800-2023 Sec 11.12. Fix pending.";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 82), nullptr);
}

// IEEE 1800-2023 Sec 11.12: "a let body shall be defined before it is used".
TEST_F(AssignInExprInvTest, ReportsLetUsedBeforeItsDeclaration) {
  GTEST_SKIP()
      << "HLC accepts 'initial i = late(1); let late(x) = x + 1;'; it should be an error per IEEE 1800-2023 Sec "
         "11.12. Fix pending.";
  EXPECT_NE(findEvent(EventType::UsedBeforeDeclared, 80), nullptr);
}

// IEEE 1800-2023 Sec 11.12: "No hierarchical references to let declarations are allowed."
TEST_F(AssignInExprInvTest, ReportsHierarchicalReferenceToLet) {
  GTEST_SKIP() << "HLC does not report 'let_scope u(); ... i = u.inner(1);', where inner is a let of let_scope, as an "
                  "illegal reference; it should per IEEE 1800-2023 Sec 11.12. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 81), nullptr);
}

// IEEE 1800-2023 Sec 11.12: a let can be declared in a clocking block.
TEST_F(AssignInExprInvTest, ClockingBlockDeclaresLet) {
  GTEST_SKIP()
      << "HLC reports a syntax error for 'clocking cb @(posedge clk); let in_clocking(x) = x + 1; endclocking'; "
         "it is legal per IEEE 1800-2023 Sec 11.12. Fix pending.";
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("let_clocking", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::ClockingBlock *const cb = hldb::findByName<hldb::ClockingBlock>("cb", module->getClockingBlocks());
  ASSERT_NE(cb, nullptr);
  EXPECT_NE(hldb::findByName<hldb::LetDecl>("in_clocking", cb->getLetDecls()), nullptr);
}

// IEEE 1800-2023 Sec 11.4.13: [A +/- B] is an absolute and [A +%- B] a relative tolerance range.
TEST_F(AssignInExprInvTest, InsideTakesToleranceRange) {
  GTEST_SKIP()
      << "HLC reports a syntax error for '7 inside {[7 +/- 1]}'; it is legal per IEEE 1800-2023 Sec 11.4.13. Fix "
         "pending.";
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("tolerance", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);
  const hldb::Assignment *const assignment = module->getProcesses()->front()->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr);
  const hldb::Operation *const inside = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(inside, nullptr);
  EXPECT_EQ(inside->getOpType(), vpiInsideOp);
  EXPECT_EQ(inside->getDecompile(), "7 inside {[7 +/- 1]}");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
