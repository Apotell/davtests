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
// Arguments: sky130_fd_sc_hd__mux2i.functional.hlc
// Source: tests/Sky130Cell/models/udp_mux_2to1_n/sky130_fd_sc_hd__udp_mux_2to1_n.v
//
// CompIllegalUdpDeclaration: the output port shall be the first port of a UDP (Sec 29.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Sky130FdScHdMux2iFunctionalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sky130_fd_sc_hd__mux2i.functional.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Sky130FdScHdMux2iFunctionalTest, ReportsCompIllegalUdpDeclaration) {
  // line 36: primitive sky130_fd_sc_hd__udp_mux_2to1_N (
  EXPECT_NE(
      findEvent(EventType::CompIllegalUdpDeclaration, std::string_view("sky130_fd_sc_hd__udp_mux_2to1_N"), 36, 11),
      nullptr)
      << "sky130_fd_sc_hd__udp_mux_2to1_N at line 36";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
