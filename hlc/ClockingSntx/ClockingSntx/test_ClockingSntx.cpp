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
// Arguments: ClockingSntx.hlc
// Source: tests/ClockingSntx/dut.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClockingSntxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClockingSntx.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClockingSntxTest, ReportsCompProgramObsoleteUsage) {
  // line 7: program test(
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 7, 10), nullptr)
      << "test at line 7";
}

TEST_F(ClockingSntxTest, ReportsCompUndefinedVariable) {
  // line 2: clocking mem @(clock);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clock"), 2, 17), nullptr)
      << "clock at line 2";
  // line 3: input instruction = { opcode, regA, regB[3:1] };
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("opcode"), 3, 24), nullptr)
      << "opcode at line 3";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("regA"), 3, 32), nullptr) << "regA at line 3";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("regB"), 3, 38), nullptr) << "regB at line 3";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
