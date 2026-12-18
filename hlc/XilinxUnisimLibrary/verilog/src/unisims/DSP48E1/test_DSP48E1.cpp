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
// Arguments: DSP48E1.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/DSP48E1.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DSP48E1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DSP48E1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DSP48E1Test, DoesNotReportCompIllegalPrimitiveTerminal) {
  GTEST_SKIP() << "Known HLC defect, false positive: in an array of buf instances, a terminal whose width equals the "
                  "number of instances is split one bit per instance (Sec 28.3.6, 23.3.3.5); here the widths match";
  // line 371: buf b_acout_o[MSB_ACOUT:0] (ACOUT, qacout_o_mux);
  EXPECT_EQ(findEvent(EventType::CompIllegalPrimitiveTerminal, std::string_view("ACOUT"), 371, 33), nullptr)
      << "ACOUT at line 371";
  // line 372: buf b_bcout_o[MSB_BCOUT:0] (BCOUT, qbcout_o_mux);
  EXPECT_EQ(findEvent(EventType::CompIllegalPrimitiveTerminal, std::string_view("BCOUT"), 372, 33), nullptr)
      << "BCOUT at line 372";
  // line 374: buf b_carryout[MSB_CARRYOUT:0] (CARRYOUT, carryout_x_o);
  EXPECT_EQ(findEvent(EventType::CompIllegalPrimitiveTerminal, std::string_view("CARRYOUT"), 374, 37), nullptr)
      << "CARRYOUT at line 374";
  // line 377: buf b_p_o[MSB_P:0] (P, qp_o_mux);
  EXPECT_EQ(findEvent(EventType::CompIllegalPrimitiveTerminal, std::string_view("P"), 377, 25), nullptr)
      << "P at line 377";
  // line 378: buf b_pcout_o[MSB_PCOUT:0] (PCOUT, qp_o_mux);
  EXPECT_EQ(findEvent(EventType::CompIllegalPrimitiveTerminal, std::string_view("PCOUT"), 378, 33), nullptr)
      << "PCOUT at line 378";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
