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

// Tests for tests/YosysTestSuite/sat/asserts.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a concurrent assertion with no clock, next to an immediate assertion in a procedure.
// Checked:
//   - 'assert property (y !== 1'b1);' (line 13) is written outside a procedure, with no clocking event of its own
//     and no default clocking, so no clock can be inferred, which is an error (16.14.6, 16.16):
//     CompNoInferredClock, at the assertion
//   - The module holds that one concurrent assertion, an assert (16.14.1)
//   - 'reg [2:0] state;' (line 3) is a 3-bit variable
//   - 'assert(state < 3);' (line 8) is an immediate assertion, a simple one (no #0 or final), in the else branch
//     of the always procedure (16.3)
//
// Source under test (line numbers match the .v file):
//    1  // http://www.reddit.com/r/yosys/comments/1vljks/new_support_for_systemveriloglike_asserts/
//    2  module test(input clk, input rst, output y);
//    3  reg [2:0] state;
//    4  always @(posedge clk) begin
//    5      if (rst || state == 3) begin
//    6          state <= 0;
//    7      end else begin
//    8          assert(state < 3);
//    9          state <= state + 1;
//   10      end
//   11  end
//   12  assign y = state[2];
//   13  assert property (y !== 1'b1);
//   14  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/begin.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/if_else.h>
#include <hldb/immediate_assert.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteAssertsVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "asserts.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("test", m_design->getAllModules()); }
};

// 16.14.6: line 13, 'assert property (y !== 1'b1);' has no clock to infer.
TEST_F(YosysTestSuiteAssertsVTest, ReportsCompNoInferredClock) {
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, 13, 1), nullptr)
      << "16.14.6: the assertion at line 13 has no clocking event and there is no default clocking";
}

// 16.14.1: line 13, the module's only concurrent assertion is an assert.
TEST_F(YosysTestSuiteAssertsVTest, ConcurrentAssertion) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  ASSERT_NE(module->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(module->getConcurrentAssertions()->size(), 1u) << "16.14: one concurrent assertion, at line 13";
  const hldb::ConcurrentAssertions *const assertion = module->getConcurrentAssertions()->at(0);
  EXPECT_EQ(assertion->getAnyType(), hldb::AnyType::Assert) << "16.14.1: 'assert property' is an assert";
  EXPECT_EQ(assertion->getStartLine(), 13u);
}

// 6.11.2: line 3, 'reg [2:0] state;'
TEST_F(YosysTestSuiteAssertsVTest, StateIsAThreeBitVariable) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  const hldb::Variable *const state = hldb::findByName<hldb::Variable>("state", module->getVariables());
  ASSERT_NE(state, nullptr) << "6.11.2: a reg declaration declares a variable";
  EXPECT_EQ(hldb::getBitWidth(state).value_or(0), 3u) << "6.9.1: [2:0] is 3 bits";
}

// 16.3: line 8, 'assert(state < 3);' -- an immediate assertion is a procedural statement
TEST_F(YosysTestSuiteAssertsVTest, ImmediateAssertionInTheProcedure) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: the module has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: one always procedure, lines 4-11";
  const hldb::Always *const always = any_cast<hldb::Always>(module->getProcesses()->at(0));
  ASSERT_NE(always, nullptr) << "9.2.2: lines 4-11 are an always procedure";
  const hldb::EventControl *const control = always->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: line 4, '@(posedge clk)'";
  const hldb::Begin *const body = control->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "9.3.1: lines 4-11, 'begin ... end'";
  ASSERT_NE(body->getStmts(), nullptr) << "9.3.1: the block of lines 4-11 is empty";
  ASSERT_EQ(body->getStmts()->size(), 1u) << "12.4: the block holds one if statement";
  const hldb::IfElse *const choice = any_cast<hldb::IfElse>(body->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "12.4: lines 5-10 are an if statement with an else";
  const hldb::Begin *const otherwise = choice->getElseStmt<hldb::Begin>();
  ASSERT_NE(otherwise, nullptr) << "12.4: lines 7-10, the else branch is a begin-end block";
  ASSERT_NE(otherwise->getStmts(), nullptr) << "9.3.1: the block of lines 7-10 is empty";
  ASSERT_EQ(otherwise->getStmts()->size(), 2u) << "9.3.1: the assertion and the assignment of state";
  const hldb::ImmediateAssert *const assertion = any_cast<hldb::ImmediateAssert>(otherwise->getStmts()->at(0));
  ASSERT_NE(assertion, nullptr) << "16.3: line 8 is an immediate assertion";
  EXPECT_FALSE(assertion->getIsDeferred()) << "16.3: with no #0 or final, it is a simple immediate assertion";
  EXPECT_FALSE(assertion->getIsFinal()) << "16.4: it is not a final deferred assertion";
  const hldb::Operation *const condition = assertion->getExpr<hldb::Operation>();
  ASSERT_NE(condition, nullptr) << "16.3: the expression of the assertion is 'state < 3'";
  EXPECT_EQ(condition->getOpType(), vpiLtOp) << "11.4.4: '<'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
