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
// Arguments: read_verilog_task_func.hlc
// Source: tests/YosysTests/frontends/read_verilog_task_func/top.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ReadVerilogTaskFuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_verilog_task_func.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ReadVerilogTaskFuncTest, ReportsCompUndefinedVariable) {
  // line 110: assign e = myfunction (a,b,c,d);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 110, 24), nullptr) << "a at line 110";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 110, 26), nullptr) << "b at line 110";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("c"), 110, 28), nullptr) << "c at line 110";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("d"), 110, 30), nullptr) << "d at line 110";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
