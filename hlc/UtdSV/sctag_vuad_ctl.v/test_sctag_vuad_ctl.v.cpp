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
// Arguments: sctag_vuad_ctl.v.hlc
// Source: tests/UtdSV/sctag_vuad_ctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagVuadCtlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_vuad_ctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagVuadCtlVTest, ReportsUnsupportedTypespec) {
  // line 191: clken_buf clk_buf (.clk(clk_1), .rclk(rclk), .enb_l(sehold), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 191, 1), nullptr)
      << "clken_buf at line 191";
  // line 195: mux2ds #(2) mux_addr1to0_px2(.dout (addr1to0_px2[1:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 195, 1), nullptr)
      << "mux2ds at line 195";
  // line 201: dff_s #(2) ff_addr1to0_c1 (.din(addr1to0_px2[1:0]), .clk(clk_1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 201, 1), nullptr)
      << "dff_s at line 201";
  // line 205: mux2ds #(2) mux_addr9to8_px2(.dout (addr9to8_px2[1:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 205, 1), nullptr)
      << "mux2ds at line 205";
  // line 211: dff_s #(2) ff_addr9to8_c1 (.din(addr9to8_px2[1:0]), .clk(clk_1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 211, 1), nullptr)
      << "dff_s at line 211";
  // line 216: mux2ds #(1) mux_addr7_px2(.dout (addr7_px2) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 216, 1), nullptr)
      << "mux2ds at line 216";
  // line 222: dff_s #(1) ff_addr7_c1 (.din(addr7_px2), .clk(clk_1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 222, 1), nullptr)
      << "dff_s at line 222";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
