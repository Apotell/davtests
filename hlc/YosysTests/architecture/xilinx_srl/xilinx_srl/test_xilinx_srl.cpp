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
// Arguments: xilinx_srl.hlc
// Source: tests/YosysTests/architecture/xilinx_srl/testbench.v
//
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class XilinxSrlTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "xilinx_srl.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A signed actual connected to an unsigned port (or the reverse) is legal, the value being converted as
// in an assignment (IEEE 1800-2023 23.3.3.8); HLC warns about the signedness difference. clk and in are
// unsigned regs connected to 'input signed clk, in' of top.
TEST_F(XilinxSrlTest, ReportsSignedUnsignedPortConn) {
  // line 23: .in(in),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("in"), 23, 15), nullptr) << "in at line 23";
  // line 22: top uut ( .clk(clk),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("clk"), 22, 15), nullptr) << "clk at line 22";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
