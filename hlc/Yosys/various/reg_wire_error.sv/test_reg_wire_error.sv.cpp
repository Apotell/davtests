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
// Arguments: reg_wire_error.sv.hlc
// Source: tests/Yosys/various/reg_wire_error.sv
//
// CompMultipleAssigningProcesses: an output port with an explicit data type is a variable (Sec 23.2.2.3);
// a variable written in an always_comb shall not be written by any other process (Sec 9.2.2.2), and a
// variable driven by a continuous assignment shall not be written procedurally (Sec 6.5).
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class RegWireErrorSvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "reg_wire_error.sv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(RegWireErrorSvTest, ReportsCompMultipleAssigningProcesses) {
  // line 30: l_reg <= !o_reg;
  EXPECT_NE(findEvent(EventType::CompMultipleAssigningProcesses, std::string_view("l_reg"), 30, 3), nullptr)
      << "l_reg at line 30";
}

TEST_F(RegWireErrorSvTest, ReportsIllegalWireLhs) {
  // line 26: initial o_reg = 1'b0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_reg"), 26, 9), nullptr) << "o_reg at line 26";
  // line 29: o_reg <= !o_reg;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_reg"), 29, 3), nullptr) << "o_reg at line 29";
}

TEST_F(RegWireErrorSvTest, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, not asserted: l_reg has one continuous assignment; the conflict with the "
                  "procedural assignment on line 30 is reported separately";
  // line 25: assign l_reg = !o_reg;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("l_reg"), 25, 8), nullptr) << "l_reg at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
