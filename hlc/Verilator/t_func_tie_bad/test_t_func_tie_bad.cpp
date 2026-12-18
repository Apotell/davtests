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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: t_func_tie_bad.hlc
// Source: tests/Verilator/t_func_tie_bad.v
//
// CompUnusedReturnValue: calling a nonvoid function as if it has no return value shall be legal, but
// shall issue a warning (Sec 13.4.1).
// CompIllegalAssignmentLhs: the actual argument of an output formal is assigned when the subroutine
// returns (Sec 13.5.1), so it shall be a valid left-hand side; a constant is not.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TFuncTieBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_func_tie_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TFuncTieBadTest, ReportsCompUnusedReturnValue) {
  // line 10: func(0, 1'b1);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("func"), 10, 7), nullptr) << "func at line 10";
}

TEST_F(TFuncTieBadTest, ReportsCompIllegalAssignmentLhs) {
  // line 10: func(0, 1'b1);
  EXPECT_NE(findEvent(EventType::CompIllegalAssignmentLhs, std::string_view("b"), 10, 15), nullptr) << "b at line 10";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
