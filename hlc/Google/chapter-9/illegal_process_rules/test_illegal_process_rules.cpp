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

// Rules on processes, IEEE 1800-2023 Clause 9. Every case is illegal except where marked:
// - 9.2.2.2, 9.2.2.3, 9.2.2.4: "The variables assigned on the left-hand side of assignments shall not
//   be assigned by any other process", for always_comb, always_latch and always_ff. Writing different
//   bits of one variable from two always_comb procedures (e[0], e[1]) is legal. For always_ff this
//   includes "variables assigned within functions called by the procedure" (f, written by set_f).
// - 9.2.2.4: "The always_ff procedure imposes the restriction that it contains one and only one event
//   control and no blocking timing controls."
// - 9.2.3: "The only statements allowed inside a final procedure are those permitted inside a function
//   declaration"; a function has no time-controlling statements (13.4).
// - 9.3.2: "A return statement within the context of a fork-join block is illegal", also inside a
//   begin-end block nested in the fork.
// - 9.4.2: "Event expressions shall return singular values": @(arr) on an unpacked array.
// - 9.4.2.4: "automatic variables used as sequence arguments shall result in an error."
// - 9.6.2: "The disable statement can be used to disable named blocks within a function, but cannot be
//   used to disable functions."
// - 9.7: "attempts to call new shall not create a new process and shall instead result in an error. The
//   process class cannot be extended." process::self() is legal.
// Arguments: illegal_process_rules.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalProcessRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_process_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalProcessRulesTest, ReportsOtherWriterOfAlwaysCombVariable) {
  EXPECT_NE(findEvent(EventType::MultipleAssigningProcesses, "a", 23, 11), nullptr) << "initial a = 1";
}

TEST_F(IllegalProcessRulesTest, ReportsOtherWriterOfAlwaysLatchVariable) {
  EXPECT_NE(findEvent(EventType::MultipleAssigningProcesses, "c", 25, 15), nullptr) << "always @(b) c = b";
}

TEST_F(IllegalProcessRulesTest, ReportsOtherWriterOfAlwaysFfVariable) {
  EXPECT_NE(findEvent(EventType::MultipleAssigningProcesses, "d", 27, 11), nullptr) << "initial d = 0";
}

TEST_F(IllegalProcessRulesTest, ReportsSecondEventControlInAlwaysFf) {
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, "ff_timing", 35, 5), nullptr)
      << "@(negedge clk) a <= 0";
}

TEST_F(IllegalProcessRulesTest, ReportsDelayInAlwaysFf) {
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, "ff_timing", 38, 5), nullptr) << "#1 b <= d";
}

TEST_F(IllegalProcessRulesTest, ReportsEventControlInFinal) {
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, "final_timing", 44, 5), nullptr)
      << "@(b) $display(...)";
}

TEST_F(IllegalProcessRulesTest, ReportsDelayInFinal) {
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, "final_timing", 46, 9), nullptr) << "final #5 a = 1";
}

TEST_F(IllegalProcessRulesTest, ReportsAutomaticSequenceArgument) {
  EXPECT_NE(findEvent(EventType::IllegalAutomaticLifetime, "v", 56, 9), nullptr) << "@(s(v))";
}

TEST_F(IllegalProcessRulesTest, ReportsExtendingProcess) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "process", 60, 22), nullptr) << "extends process";
}

TEST_F(IllegalProcessRulesTest, ReportsNewOfProcess) {
  EXPECT_NE(findEvent(EventType::IllegalConstruction, "process", 66, 9), nullptr) << "p = new";
}

TEST_F(IllegalProcessRulesTest, ReportsOtherWriterOfVariableWrittenByFunctionCalledFromAlwaysFf) {
  EXPECT_NE(findEvent(EventType::MultipleAssigningProcesses, "f", 77, 11), nullptr) << "initial f = 0";
}

TEST_F(IllegalProcessRulesTest, ReportsEventExpressionThatIsNotSingular) {
  EXPECT_NE(findEvent(EventType::IllegalEventExpression, "arr", 92, 13), nullptr) << "@(arr) on int arr[4]";
}

TEST_F(IllegalProcessRulesTest, ReportsDisableOfFunction) {
  EXPECT_NE(findEvent(EventType::IllegalDisableTarget, "f2", 97, 13), nullptr) << "disable f2; inside function f2";
}

TEST_F(IllegalProcessRulesTest, ReportsReturnInBlockNestedInFork) {
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, "t", 84, 9), nullptr) << "return";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
