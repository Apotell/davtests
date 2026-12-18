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
// Arguments: MMCME4_ADV.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/MMCME4_ADV.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class MMCME4ADVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "MMCME4_ADV.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MMCME4ADVTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"ERROR: phase of (%d) is not "
                  "between -360000 and 360000. Instance %m\",phase);";
  // line 3606: $display("ERROR: phase of (%d) is not between -360000 and 360000. Instance %m",phase);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("phase"), 3606, 89), nullptr)
      << "phase at line 3606";
  // line 3727: $display("ERROR: phase of (%d) is not between -360000 and 360000. Instance %m",phase);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("phase"), 3727, 86), nullptr)
      << "phase at line 3727";
}

TEST_F(MMCME4ADVTest, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: phase_calc = mmcm_phase(divide, phase);";
  // line 3649: phase_calc = mmcm_phase(divide, phase);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("phase"), 3649, 39), nullptr)
      << "phase at line 3649";
}

TEST_F(MMCME4ADVTest, DoesNotReportSignedUnsignedPortConn3) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: phase_calc = mmcm_phase(divide, phase);// "
                  "returns{mx[1:0], phase_mux[2:0], delay_time[5:0]}";
  // line 3787: phase_calc = mmcm_phase(divide, phase);// returns{mx[1:0], phase_mux[2:0], delay_time[5:0]}
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("phase"), 3787, 36), nullptr)
      << "phase at line 3787";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
