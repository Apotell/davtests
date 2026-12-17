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
// Arguments: ClockingDrive.hlc
// Source: tests/ClockingDrive/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClockingDriveTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClockingDrive.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClockingDriveTest, ReportsCompUndefinedVariable) {
  // line 6: default clocking cb @(posedge clk); // Assume clk has a period of #10 units
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk"), 6, 31), nullptr) << "clk at line 6";
  // line 10: #3 cb.v <= expr1; // Matures in cycle 1; equivalent to ##1 cb.v <= expr1
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("expr1"), 10, 12), nullptr)
      << "expr1 at line 10";
  // line 13: cb.a <= c; // The value of a will change in the Re-NBA region
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("c"), 13, 13), nullptr) << "c at line 13";
  // line 20: bus.data <= ##2 r; // remember the value of r and then drive
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("r"), 20, 21), nullptr) << "r at line 20";
  // line 22: bus.data <= #4 r; // error: regular intra-assignment delay not allowed
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("r"), 22, 20), nullptr) << "r at line 22";
  // line 25: cb.v <= expr1; // Matures in cycle 1, v is assigned expr1
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("expr1"), 25, 13), nullptr)
      << "expr1 at line 25";
  // line 26: cb.v <= ##2 expr2; // Matures in cycle 3
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("expr2"), 26, 17), nullptr)
      << "expr2 at line 26";
  // line 27: #1 cb.v <= ##2 expr3; // Matures in cycle 3
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("expr3"), 27, 20), nullptr)
      << "expr3 at line 27";
  // line 30: @(x); // x is triggered by reactive stimulus running in same time step
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("x"), 30, 3), nullptr) << "x at line 30";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
