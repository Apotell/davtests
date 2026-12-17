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
// Arguments: OVMSwitch.hlc
// Source: tests/OVMSwitch/interface.sv
// Source: tests/OVMSwitch/Receiver.sv
//
// CompIllegalNetDataType: an input port without a port kind defaults to a net (Sec 23.2.2.3), and the
// data type of a net shall be a 4-state type (Sec 6.7.1); bit is 2-state.
// CompUnusedReturnValue: calling a nonvoid function as a statement is legal but shall issue a warning
// (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class OVMSwitchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "OVMSwitch.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(OVMSwitchTest, ReportsCompIllegalNetDataType) {
  // interface.sv:19: interface mem_interface(input bit clock);
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clock"), 19, 35), nullptr)
      << "clock at interface.sv:19";
  // interface.sv:45: interface input_interface(input bit clock);
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clock"), 45, 37), nullptr)
      << "clock at interface.sv:45";
  // interface.sv:69: interface output_interface(input bit clock);
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clock"), 69, 38), nullptr)
      << "clock at interface.sv:69";
}

TEST_F(OVMSwitchTest, ReportsCompUnusedReturnValue) {
  // Receiver.sv:66: pkt.unpack_bytes(bytes);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("unpack_bytes"), 66, 14), nullptr)
      << "unpack_bytes at Receiver.sv:66";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
