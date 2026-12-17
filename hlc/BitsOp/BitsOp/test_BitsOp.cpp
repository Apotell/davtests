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
// Arguments: BitsOp.hlc
// Source: tests/BitsOp/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BitsOpTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BitsOp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BitsOpTest, ReportsCompUndefinedVariable) {
  // line 119: if (shift_dr) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("shift_dr"), 119, 9), nullptr)
      << "shift_dr at line 119";
  // line 120: if (dmi_access) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("dmi_access"), 120, 11), nullptr)
      << "dmi_access at line 120";
  // line 121: dr_d = {dmi_tdi, dr_q[$bits(dr_q)-1:1]};
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("dmi_tdi"), 121, 17), nullptr)
      << "dmi_tdi at line 121";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
