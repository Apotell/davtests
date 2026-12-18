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
// Arguments: t_func_bad.hlc
// Source: tests/Verilator/t_func_bad.v
//
// CompMissingArgument: a formal argument without a default needs an actual argument in the call
// (Sec 13.5.3).
// CompIllegalAssignmentLhs: the actual argument of an output formal is assigned when the subroutine
// returns (Sec 13.5.1), so it shall be a valid left-hand side; a constant is not.
// CompUnusedReturnValue: calling a nonvoid function as if it has no return value shall be legal, but
// shall issue a warning (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TFuncBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_func_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TFuncBadTest, ReportsCompMissingArgument) {
  // line 8: if (add(3'd1) != 0) $stop; // Too few args
  EXPECT_NE(findEvent(EventType::CompMissingArgument, std::string_view("from2"), 8, 11), nullptr) << "from2 at line 8";
  // line 10: x; // Too few args
  EXPECT_NE(findEvent(EventType::CompMissingArgument, std::string_view("y"), 10, 7), nullptr) << "y at line 10";
}

TEST_F(TFuncBadTest, ReportsCompIllegalAssignmentLhs) {
  // line 11: if (hasout(3'd1) != 0) $stop; // outputs
  EXPECT_NE(findEvent(EventType::CompIllegalAssignmentLhs, std::string_view("illegal_output"), 11, 18), nullptr)
      << "illegal_output at line 11";
}

TEST_F(TFuncBadTest, ReportsCompUnusedReturnValue) {
  // line 13: f(.j(1), .no_such(2)); // Name mismatch
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f"), 13, 7), nullptr) << "f at line 13";
  // line 14: f(.dup(1), .dup(3)); // Duplicate
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f"), 14, 7), nullptr) << "f at line 14";
  // line 15: f(1,2,3); // Too many
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f"), 15, 7), nullptr) << "f at line 15";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
