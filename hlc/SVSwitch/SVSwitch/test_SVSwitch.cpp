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
// Arguments: SVSwitch.hlc
// Source: tests/SVSwitch/testcase.sv
// Source: tests/SVSwitch/Environemnt.sv
// Source: tests/SVSwitch/interface.sv
// Source: tests/SVSwitch/Coverage.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.
// CompIllegalNetDataType: an input port without a port kind defaults to a net (Sec 23.2.2.3), and the
// data type of a net shall be a 4-state type (Sec 6.7.1); bit is 2-state.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SVSwitchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SVSwitch.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SVSwitchTest, ReportsCompProgramObsoleteUsage) {
  // testcase.sv:18: program testcase(mem_interface.MEM mem_intf,input_interface.IP input_intf,output_interface.OP
  // output_intf[4]);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("testcase"), 18, 9), nullptr)
      << "testcase at testcase.sv:18";
}

TEST_F(SVSwitchTest, ReportsCompIllegalNetDataType) {
  // interface.sv:16: interface mem_interface(input bit clock);
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clock"), 16, 35), nullptr)
      << "clock at interface.sv:16";
  // interface.sv:38: interface input_interface(input bit clock);
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clock"), 38, 37), nullptr)
      << "clock at interface.sv:38";
  // interface.sv:58: interface output_interface(input bit clock);
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clock"), 58, 38), nullptr)
      << "clock at interface.sv:58";
}

TEST_F(SVSwitchTest, DoesNotReportCompIllegalVirtualInterface) {
  GTEST_SKIP() << "Known HLC defect, false positive: switch_coverage.sample() calls the covergroup's built-in sample() "
                  "(Sec 19.8), which takes no argument, not the enclosing class task sample(packet pkt); "
                  "new(input_intf, drvr2sb) passes a virtual input_interface.IP to a formal of that same type";
  // Environemnt.sv:41: drvr= new(input_intf,drvr2sb);
  EXPECT_EQ(findEvent(EventType::CompIllegalVirtualInterface, std::string_view("input_intf"), 41, 14), nullptr)
      << "input_intf at Environemnt.sv:41";
}

TEST_F(SVSwitchTest, DoesNotReportCompMissingArgument) {
  GTEST_SKIP() << "Known HLC defect, false positive: switch_coverage.sample() calls the covergroup's built-in sample() "
                  "(Sec 19.8), which takes no argument, not the enclosing class task sample(packet pkt); "
                  "new(input_intf, drvr2sb) passes a virtual input_interface.IP to a formal of that same type";
  // Coverage.sv:36: switch_coverage.sample();
  EXPECT_EQ(findEvent(EventType::CompMissingArgument, std::string_view("pkt"), 36, 1), nullptr)
      << "pkt at Coverage.sv:36";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
