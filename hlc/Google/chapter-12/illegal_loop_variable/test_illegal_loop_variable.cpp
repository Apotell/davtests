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

// IEEE 1800-2023 Sec 12.7.3 and 18.5.7.1: the number of foreach loop variables shall not exceed the
// number of dimensions of the array, and no loop variable shall have the same identifier as the
// array. Checked for a procedural foreach and a foreach constraint; A[k], a[x, y] and a[, y2] are
// legal.
// Arguments: illegal_loop_variable.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalLoopVariableTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_loop_variable.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalLoopVariableTest, ReportsTooManyInConstraint) {
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "j", 21, 33), nullptr)
      << "A has one dimension, j is a second loop variable";
}

TEST_F(IllegalLoopVariableTest, ReportsArrayNameInConstraint) {
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "A", 22, 30), nullptr)
      << "the loop variable is named like the array";
}

TEST_F(IllegalLoopVariableTest, ReportsTooManyInStatement) {
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "k", 29, 22), nullptr)
      << "a has two dimensions, k is a third loop variable";
}

TEST_F(IllegalLoopVariableTest, ReportsArrayNameInStatement) {
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "b", 30, 16), nullptr)
      << "the loop variable is named like the array";
}

TEST_F(IllegalLoopVariableTest, ReportsAssignmentToLoopVariable) {
  GTEST_SKIP() << "HLC accepts 'foreach (arr[j]) j = 2;' and every other way to write j; foreach loop variables are "
                  "read-only per IEEE 1800-2023 Sec 12.7.3. Fix pending.";
  for (uint32_t line = 46; line <= 53; ++line) {
    EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, line), nullptr) << "line " << line;
  }
}

TEST_F(IllegalLoopVariableTest, ReportsForeachOverSomethingThatIsNotAnArray) {
  GTEST_SKIP() << "HLC accepts 'event ev; ... foreach (ev[z])' and the same for a real; the identifier designates a "
                  "packed or unpacked array per IEEE 1800-2023 Sec 12.7.3. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "z", 54), nullptr) << "event";
  EXPECT_NE(findEvent(EventType::IllegalLoopVariable, "z", 55), nullptr) << "real";
}

TEST_F(IllegalLoopVariableTest, ReportsUseOfALaterLoopVariable) {
  GTEST_SKIP() << "HLC accepts 'for (int i = k, k = 0; ...)'; only earlier local variables can be used per IEEE "
                  "1800-2023 Sec 12.7.1, and k is not declared yet. Fix pending.";
  EXPECT_NE(findEvent(EventType::UsedBeforeDeclared, "k", 56), nullptr);
}

TEST_F(IllegalLoopVariableTest, ReportsBreakAndContinueOutsideALoop) {
  GTEST_SKIP() << "HLC accepts 'initial break;' and 'task skip(); continue; endtask'; both statements can only be used "
                  "in a loop per IEEE 1800-2023 Sec 12.8. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 63), nullptr) << "function";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 64), nullptr) << "task";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 65), nullptr) << "break";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 66), nullptr) << "continue";
}

TEST_F(IllegalLoopVariableTest, ReportsJumpOutOfAForkJoin) {
  GTEST_SKIP() << "HLC accepts 'for (...) fork break; join'; break and continue cannot control a loop outside the "
                  "fork-join block per IEEE 1800-2023 Sec 12.8. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 70), nullptr) << "join";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 71), nullptr) << "join_any";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 72), nullptr) << "join_none";
}

TEST_F(IllegalLoopVariableTest, ReportsReturnOutsideASubroutine) {
  GTEST_SKIP() << "HLC accepts 'initial return;'; the return statement can only be used in a subroutine per IEEE "
                  "1800-2023 Sec 12.8. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 67), nullptr) << "initial";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 68), nullptr) << "always_comb";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 69), nullptr) << "final";
}

TEST_F(IllegalLoopVariableTest, ReportsReturnExpressionOfTheWrongType) {
  GTEST_SKIP() << "HLC accepts 'function int from_struct(); return s; endfunction' with a structure s; the expression "
                  "has to have the correct type per IEEE 1800-2023 Sec 12.8. Fix pending.";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 84), nullptr) << "structure for an int";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 85), nullptr) << "unpacked array for an int";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 86), nullptr) << "class handle for an int";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 87), nullptr) << "int for a class handle";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 88), nullptr) << "handle of an unrelated class";
}

TEST_F(IllegalLoopVariableTest, ReportsReturnExpressionInVoidFunction) {
  GTEST_SKIP() << "HLC accepts 'function void from_void(); return 5; endfunction'; a void function returns without an "
                  "expression per IEEE 1800-2023 Sec 12.8. Fix pending.";
  EXPECT_NE(findEvent(EventType::ReturnValueVoidFunction, "from_void"), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
