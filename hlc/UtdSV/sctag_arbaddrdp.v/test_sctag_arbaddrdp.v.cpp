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
// Arguments: sctag_arbaddrdp.v.hlc
// Source: tests/UtdSV/sctag_arbaddrdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagArbaddrdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_arbaddrdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagArbaddrdpVTest, ReportsUnsupportedTypespec) {
  // line 267: zzecc_sctag_30b_cor ecc_corr(.din({err_tag_c4[29:6]}),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_30b_cor"), 267, 1), nullptr)
      << "zzecc_sctag_30b_cor at line 267";
  // line 281: zzpar32 par_bit (.z(par_err_tag_c4), .d({err_tag_c4[29:0],2'b0}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 281, 1), nullptr)
      << "zzpar32 at line 281";
  // line 285: dff_s #(28) ff_tecc_corr_tag_c2 (.din(tecc_corr_tag_c1[27:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 285, 1), nullptr)
      << "dff_s at line 285";
  // line 297: mux2ds #(40) mux_mux2_instr_px2(.dout (mux2_addr_px2[39:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 297, 1), nullptr)
      << "mux2ds at line 297";
  // line 301: mux2ds #(40) mux_mux3_instr_px2(.dout (mux3_addr_px2[39:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 301, 1), nullptr)
      << "mux2ds at line 301";
  // line 305: mux2ds #(40) mux_mux4_instr_px2(.dout (mux4_addr_px2[39:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 305, 1), nullptr)
      << "mux2ds at line 305";
  // line 325: clken_buf ckbuf_data_ecc_idx
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 325, 1), nullptr)
      << "clken_buf at line 325";
  // line 329: dffr_s #(10) ff_data_ecc_idx (.din(data_ecc_idx_plus1[9:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 329, 1), nullptr)
      << "dffr_s at line 329";
  // line 334: dff_s #(10) ff_bist_vuad_idx_px2 (.din(bist_vuad_idx_px1[9:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 334, 1), nullptr)
      << "dff_s at line 334";
  // line 339: mux2ds #(10) mux_vuad_acc_idx_px2(.dout ( vuad_acc_idx_px2[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 339, 1), nullptr)
      << "mux2ds at line 339";
  // line 345: mux2ds #(10) mux_vuad_idx2_px2(.dout (vuad_idx2_px2[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 345, 1), nullptr)
      << "mux2ds at line 345";
  // line 388: clken_buf ckbuf_idx_hold
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 388, 1), nullptr)
      << "clken_buf at line 388";
  // line 392: dff_s #(10) ff_idx_hold_c2 (.din(arbdp_addr_c2[17:8]), .clk(clk_idx_hold),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 392, 1), nullptr)
      << "dff_s at line 392";
  // line 396: mux3ds #(10) mux_tag_idx_px(.dout ( tag_acc_idx_px2[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 396, 1), nullptr)
      << "mux3ds at line 396";
  // line 404: mux2ds #(10) mux_mux_idx2_px2(.dout (mux_idx2_px2[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 404, 1), nullptr)
      << "mux2ds at line 404";
  // line 410: mux2ds #(10) mux_data_idx_px2(.dout (data_idx_px2[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 410, 1), nullptr)
      << "mux2ds at line 410";
  // line 434: dff_s #(10) ff_scdata_idx_c1 (.din(data_idx_px2[9:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 434, 1), nullptr)
      << "dff_s at line 434";
  // line 437: mux2ds #(10) mux_c2stall(.dout (stall_idx_c1[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 437, 1), nullptr)
      << "mux2ds at line 437";
  // line 447: mux2ds #(10) mux_data_idx_c1(.dout (data_bist_idx_c1[9:0] ) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 447, 1), nullptr)
      << "mux2ds at line 447";
  // line 454: dff_s #(10) ff_scdata_idx_c2 (.din(data_bist_idx_c1[9:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 454, 1), nullptr)
      << "dff_s at line 454";
  // line 468: mux2ds #(28) mux_tag_acc_data_px2(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 468, 1), nullptr)
      << "mux2ds at line 468";
  // line 478: mux2ds #(28) mux_tag_stalled_data(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 478, 1), nullptr)
      << "mux2ds at line 478";
  // line 486: mux2ds #(28) mux_tag_wrdata_px2(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 486, 1), nullptr)
      << "mux2ds at line 486";
  // line 495: mux2ds #(22) mux_arbdp_tagdata_px2(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 495, 1), nullptr)
      << "mux2ds at line 495";
  // line 506: dff_s #(40) ff_inst_addr_c1 (.din(mux4_addr_px2[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 506, 1), nullptr)
      << "dff_s at line 506";
  // line 514: dff_s #(40) ff_addr_c2 (.din(arbdp_addr_c1[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 514, 1), nullptr)
      << "dff_s at line 514";
  // line 530: dff_s #(40) ff_addr_c3 (.din(arbdp_addr_c2[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 530, 1), nullptr)
      << "dff_s at line 530";
  // line 545: dff_s #(40) ff_addr_c4 (.din(arbdp_addr_c3[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 545, 1), nullptr)
      << "dff_s at line 545";
  // line 552: mux2ds #(32) mux_tmp_cam_addr_c3 ( .dout (dir_cam_addr_c3[39:8]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 552, 1), nullptr)
      << "mux2ds at line 552";
  // line 560: dff_s #(40) ff_addr_c5 (.din(arbdp_addr_c4[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 560, 1), nullptr)
      << "dff_s at line 560";
  // line 563: dff_s #(40) ff_addr_c6 (.din(arbdp_addr_c5[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 563, 1), nullptr)
      << "dff_s at line 563";
  // line 572: dff_s #(40) ff_addr_c7 (.din(arbdp_addr_c6[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 572, 1), nullptr)
      << "dff_s at line 572";
  // line 581: dff_s #(40) ff_addr_c8 (.din(arbdp_addr_c7[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 581, 1), nullptr)
      << "dff_s at line 581";
  // line 586: dff_s #(40) ff_addr_c9 (.din(arbdp_addr_c8[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 586, 1), nullptr)
      << "dff_s at line 586";
  // line 589: dff_s #(40) ff_addr_c10 (.din(arbdp_addr_c9[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 589, 1), nullptr)
      << "dff_s at line 589";
  // line 592: dff_s #(40) ff_addr_c11 (.din(arbdp_addr_c10[39:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 592, 1), nullptr)
      << "dff_s at line 592";
  // line 600: mux2ds #(36) mux_arbdp_csr_addr_c9 ( .dout (arbdp_csr_addr_c9[39:4]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 600, 1), nullptr)
      << "mux2ds at line 600";
  // line 613: clken_buf ckbuf_addr_c12
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 613, 1), nullptr)
      << "clken_buf at line 613";
  // line 617: dff_s #(34) ff_arbdp_addr_c12 (.din(arbdp_addr_c11[39:6]), .clk(clk_addr_c12),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 617, 1), nullptr)
      << "dff_s at line 617";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
