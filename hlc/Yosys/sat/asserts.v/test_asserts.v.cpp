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

// Immediate and concurrent assertions (IEEE 1800-2023 Sec 16.3, Sec 16.14.6):
//
//   module test(input clk, input rst, output y);
//   reg [2:0] state;
//   always @(posedge clk) begin
//     if (rst || state == 3) state <= 0;
//     else begin assert(state < 3); state <= state + 1; end   // line 8
//   end
//   assign y = state[2];
//   assert property (y !== 1'b1);                              // line 13
//   endmodule
//
// A concurrent assertion outside a procedure, with no clocking event of its own and no default
// clocking, has no clock, which is an error (Sec 16.14.6, Sec 16.16):
// - CompNoInferredClock at line 13.
//
// Source: tests/Yosys/sat/asserts.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysAssertsVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "asserts.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("test", m_design->getAllModules()); }
};

TEST_F(YosysAssertsVTest, ReportsCompNoInferredClock) {
  // line 13: assert property (y !== 1'b1);
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, 13, 1), nullptr) << "assert property at line 13";
}

TEST_F(YosysAssertsVTest, ConcurrentAssertion) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  ASSERT_NE(module->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(module->getConcurrentAssertions()->size(), 1u);
  const hldb::ConcurrentAssertions *const assertion = module->getConcurrentAssertions()->at(0);
  EXPECT_EQ(assertion->getAnyType(), hldb::AnyType::Assert);
  EXPECT_EQ(assertion->getStartLine(), 13u);
}

TEST_F(YosysAssertsVTest, StateIsAThreeBitVariable) {
  // line 3: reg [2:0] state;
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const state = hldb::findByName<hldb::Variable>("state", module->getVariables());
  ASSERT_NE(state, nullptr) << "variable 'state' not found";
  EXPECT_EQ(hldb::getBitWidth(state).value_or(0), 3u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
