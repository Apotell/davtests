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
// Arguments: sctag_tagdp.v.hlc
// Source: tests/UtdSV/sctag_tagdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagTagdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_tagdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagTagdpVTest, ReportsUnsupportedTypespec) {
  // line 142: clken_buf clk_buf (.clk(clk_1), .rclk(rclk), .enb_l(sehold), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 142, 1), nullptr)
      << "clken_buf at line 142";
  // line 146: dff_s #(`TAG_WIDTH-6) ff_wrdata_tag_c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 146, 1), nullptr)
      << "dff_s at line 146";
  // line 150: zzecc_sctag_24b_gen tagecc0 (.din({2'b0,wrdata_tag_c1[`TAG_WIDTH-1:6]}),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_24b_gen"), 150, 1), nullptr)
      << "zzecc_sctag_24b_gen at line 150";
  // line 182: mux2ds #(32) mux_cam_addr_c3 ( .dout (lkup_addr_c3[39:8]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 182, 1), nullptr)
      << "mux2ds at line 182";
  // line 189: dff_s #(30) ff_tagdp_lkup_addr_c4 (.din(tagdp_lkup_addr_c3[39:10]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 189, 1), nullptr)
      << "dff_s at line 189";
  // line 197: mux4ds #(`TAG_WIDTH) mux_lru_tag (.dout (tagdp_evict_tag_c3[`TAG_WIDTH-1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 197, 1), nullptr)
      << "mux4ds at line 197";
  // line 219: dff_s #(`TAG_WIDTH) ff_tagdp_evict_tag_c4 (.din(tagdp_evict_tag_c3[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 219, 1), nullptr)
      << "dff_s at line 219";
  // line 222: dff_s #(`TAG_WIDTH) ff_tagdp_diag_data_c6 (.din(tagdp_evict_tag_c4[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 222, 1), nullptr)
      << "dff_s at line 222";
  // line 225: dff_s #(`TAG_WIDTH) ff_tagdp_diag_data_c7 (.din(tagdp_diag_data_c6[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 225, 1), nullptr)
      << "dff_s at line 225";
  // line 234: dff_s #(6) ff_ecc_c2 (.din(tag_acc_ecc_c1[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 234, 1), nullptr)
      << "dff_s at line 234";
  // line 237: dff_s #(6) ff_ecc_c3 (.din(tag_acc_ecc_c2[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 237, 1), nullptr)
      << "dff_s at line 237";
  // line 240: dff_s #(6) ff_ecc_c4 (.din(tag_acc_ecc_c3[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 240, 1), nullptr)
      << "dff_s at line 240";
  // line 243: dff_s #(6) ff_ecc_c5 (.din(tag_acc_ecc_c4[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 243, 1), nullptr)
      << "dff_s at line 243";
  // line 246: dff_s #(6) ff_ecc_c6 (.din(tag_acc_ecc_c5[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 246, 1), nullptr)
      << "dff_s at line 246";
  // line 249: dff_s #(6) ff_ecc_c7 (.din(tag_acc_ecc_c6[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 249, 1), nullptr)
      << "dff_s at line 249";
  // line 252: dff_s #(6) ff_ecc_c8 (.din(tag_acc_ecc_c7[5:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 252, 1), nullptr)
      << "dff_s at line 252";
  // line 259: dff_s #(1) ff_addr11_c4 (.din(lkup_addr_c3[11]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
