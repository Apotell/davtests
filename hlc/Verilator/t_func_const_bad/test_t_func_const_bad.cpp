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
// Arguments: t_func_const_bad.hlc
// Source: tests/Verilator/t_func_const_bad.v
//
// CompIllegalConstantFunction: a constant function shall not have output, inout or ref arguments
// (Sec 13.4.3).
// CompIllegalAssignmentLhs: the actual argument of an output formal is assigned when the subroutine
// returns (Sec 13.5.1), so it shall be a valid left-hand side; a constant is not.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TFuncConstBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_func_const_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TFuncConstBadTest, ReportsCompIllegalConstantFunction) {
  // line 11: localparam B1 = f_bad_output(1,2);
  EXPECT_NE(findEvent(EventType::CompIllegalConstantFunction, std::string_view("f_bad_output"), 11, 20), nullptr)
      << "f_bad_output at line 11";
}

TEST_F(TFuncConstBadTest, ReportsCompIllegalAssignmentLhs) {
  // line 11: localparam B1 = f_bad_output(1,2);
  EXPECT_NE(findEvent(EventType::CompIllegalAssignmentLhs, std::string_view("o"), 11, 35), nullptr) << "o at line 11";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
