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
// Arguments: UnitPartSelect.hlc
// Source: tests/UnitPartSelect/top.sv
//
// CompIllegalPortRedeclaration: an ANSI port declaration describes the port completely; the port identifier
// shall not be redeclared, in part or in full, inside the module body (Sec 23.2.2.2).
// CompDuplicateDeclaration: within a name space it shall be illegal to redeclare a name already declared
// (IEEE 1800-2023 Sec 3.13, 6.3).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitPartSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitPartSelect.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitPartSelectTest, ReportsCompIllegalPortRedeclaration) {
  // line 31: wire [2:0] a;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("a"), 31, 14), nullptr)
      << "a at line 31";
  // line 32: reg [2:0] b;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("b"), 32, 13), nullptr)
      << "b at line 32";
}

TEST_F(UnitPartSelectTest, ReportsCompDuplicateDeclaration) {
  // line 31: wire [2:0] a;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("a"), 31, 14), nullptr) << "a at line 31";
  // line 32: reg [2:0] b;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("b"), 32, 13), nullptr) << "b at line 32";
}

TEST_F(UnitPartSelectTest, ReportsCompUndefinedVariable) {
  // line 7: always @(posedge clk ) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk"), 7, 20), nullptr) << "clk at line 7";
  // line 11: if (InterruptStatus[0]==0) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("InterruptStatus"), 11, 9), nullptr)
      << "InterruptStatus at line 11";
  // line 14: if (ConnectionState[3:0]!=ESTABLISHED) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("ConnectionState"), 14, 9), nullptr)
      << "ConnectionState at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("ESTABLISHED"), 14, 31), nullptr)
      << "ESTABLISHED at line 14";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
