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
// Arguments: sctag_snpdp.v.hlc
// Source: tests/UtdSV/sctag_snpdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagSnpdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_snpdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagSnpdpVTest, ReportsUnsupportedTypespec) {
  // line 85: clken_buf ckbuf_1 (.clk(clk_1), .rclk(rclk), .enb_l(~snp_hdr1_wen0_s0), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 85, 1), nullptr)
      << "clken_buf at line 85";
  // line 86: dff_s #(`JBI_HDR_SZ-3) ff_instr0 (.din(jbi_req_buf[`JBI_RQ_WR64:`JBI_SZ_LO]), .clk(clk_1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 86, 1), nullptr) << "dff_s at line 86";
  // line 93: clken_buf ckbuf_2 (.clk(clk_2), .rclk(rclk), .enb_l(~snp_data1_wen0_s2), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 93, 1), nullptr)
      << "clken_buf at line 93";
  // line 94: dff_s #(2) ff_instr0_entry ( .din(rdmad_wr_entry_s2[1:0]), .clk(clk_2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 94, 1), nullptr) << "dff_s at line 94";
  // line 102: dff_s #(1) ff_instr0_poison ( .din(jbi_req_buf[`JBI_RQ_POISON]), .clk(clk_1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 102, 1), nullptr)
      << "dff_s at line 102";
  // line 110: dff_s #(8) ff_addr0_1 (.din(jbi_req_buf[`JBI_ADDR_HI:`JBI_ADDR_LO]), .clk(clk_1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 110, 1), nullptr)
      << "dff_s at line 110";
  // line 119: clken_buf ckbuf_4 (.clk(clk_4), .rclk(rclk), .enb_l(~snp_hdr2_wen0_s1), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 119, 1), nullptr)
      << "clken_buf at line 119";
  // line 120: dff_s #(32) ff_addr0_2 (.din(jbi_req_buf[31:0]), .clk(clk_4),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 120, 1), nullptr)
      << "dff_s at line 120";
  // line 129: clken_buf ckbuf_5 (.clk(clk_5), .rclk(rclk), .enb_l(~snp_data1_wen0_s2), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 129, 1), nullptr)
      << "clken_buf at line 129";
  // line 130: dff_s #(32) ff_data0_1 (.din(jbi_req_buf[31:0]), .clk(clk_5),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 130, 1), nullptr)
      << "dff_s at line 130";
  // line 140: clken_buf ckbuf_6 (.clk(clk_6), .rclk(rclk), .enb_l(~snp_data2_wen0_s3), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 140, 1), nullptr)
      << "clken_buf at line 140";
  // line 141: dff_s #(32) ff_data0_2 (.din(jbi_req_buf[31:0]), .clk(clk_6),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 141, 1), nullptr)
      << "dff_s at line 141";
  // line 153: clken_buf ckbuf_7 (.clk(clk_7), .rclk(rclk), .enb_l(~snp_hdr1_wen1_s0), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 153, 1), nullptr)
      << "clken_buf at line 153";
  // line 154: dff_s #(`JBI_HDR_SZ-3) ff_instr1 (.din(jbi_req_buf[`JBI_RQ_WR64:`JBI_SZ_LO]), .clk(clk_7),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 154, 1), nullptr)
      << "dff_s at line 154";
  // line 161: clken_buf ckbuf_8 (.clk(clk_8), .rclk(rclk), .enb_l(~snp_data1_wen1_s2), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 161, 1), nullptr)
      << "clken_buf at line 161";
  // line 162: dff_s #(2) ff_instr1_entry ( .din(rdmad_wr_entry_s2[1:0]), .clk(clk_8),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 162, 1), nullptr)
      << "dff_s at line 162";
  // line 169: dff_s #(1) ff_instr1_poison ( .din(jbi_req_buf[`JBI_RQ_POISON]), .clk(clk_7),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 169, 1), nullptr)
      << "dff_s at line 169";
  // line 177: dff_s #(8) ff_addr1_1 (.din(jbi_req_buf[`JBI_ADDR_HI:`JBI_ADDR_LO]), .clk(clk_7),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 177, 1), nullptr)
      << "dff_s at line 177";
  // line 186: clken_buf ckbuf_10 (.clk(clk_10), .rclk(rclk), .enb_l(~snp_hdr2_wen1_s1), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 186, 1), nullptr)
      << "clken_buf at line 186";
  // line 187: dff_s #(32) ff_addr1_2 (.din(jbi_req_buf[31:0]), .clk(clk_10),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 187, 1), nullptr)
      << "dff_s at line 187";
  // line 196: clken_buf ckbuf_11 (.clk(clk_11), .rclk(rclk), .enb_l(~snp_data1_wen1_s2), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 196, 1), nullptr)
      << "clken_buf at line 196";
  // line 197: dff_s #(32) ff_data1_1 (.din(jbi_req_buf[31:0]), .clk(clk_11),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 197, 1), nullptr)
      << "dff_s at line 197";
  // line 206: clken_buf ckbuf_12 (.clk(clk_12), .rclk(rclk), .enb_l(~snp_data2_wen1_s3), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 206, 1), nullptr)
      << "clken_buf at line 206";
  // line 207: dff_s #(32) ff_data1_2 (.din(jbi_req_buf[31:0]), .clk(clk_12),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 207, 1), nullptr)
      << "dff_s at line 207";
  // line 223: mux2ds #(34) mux_rdmatag_wr_addr_s2 (.dout (rdmatag_wr_addr_s2[39:6]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 223, 1), nullptr)
      << "mux2ds at line 223";
  // line 230: mux2ds #(1) mux_snpdp_rq_winv_s1 (.dout (snpdp_rq_winv_s1) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 230, 1), nullptr)
      << "mux2ds at line 230";
  // line 247: dff_s #(1) ff_snpctl_rd_ptr_d1 (.din(snpctl_rd_ptr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 247, 1), nullptr)
      << "dff_s at line 247";
  // line 250: mux2ds #(`JBI_HDR_SZ) mux_instr_px2 (.dout (snpq_arbdp_inst_px2[`JBI_HDR_SZ-1:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 250, 1), nullptr)
      << "mux2ds at line 250";
  // line 256: dff_s #(1) ff_snpctl_rd_ptr_d1_1 (.din(snpctl_rd_ptr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 256, 1), nullptr)
      << "dff_s at line 256";
  // line 259: dff_s #(1) ff_snpctl_rd_ptr_d1_2 (.din(snpctl_rd_ptr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
  // line 270: dff_s #(1) ff_snpctl_rd_ptr_d1_4 (.din(snpctl_rd_ptr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 270, 1), nullptr)
      << "dff_s at line 270";
  // line 273: dff_s #(1) ff_snpctl_rd_ptr_d1_5 (.din(snpctl_rd_ptr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 273, 1), nullptr)
      << "dff_s at line 273";
  // line 276: mux2ds #(22) mux_addr_px2_39_18 (.dout (snpq_arbdp_addr_px2[39:18]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 276, 1), nullptr)
      << "mux2ds at line 276";
  // line 282: mux2ds #(5) mux_addr_px2_17_13 (.dout (snpq_arbdp_addr_px2[17:13]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 282, 1), nullptr)
      << "mux2ds at line 282";
  // line 288: mux2ds #(5) mux_addr_px2_12_8 (.dout (snpq_arbdp_addr_px2[12:8]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 288, 1), nullptr)
      << "mux2ds at line 288";
  // line 294: mux2ds #(8) mux_addr_px2_7_0 (.dout (snpq_arbdp_addr_px2[7:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 294, 1), nullptr)
      << "mux2ds at line 294";
  // line 303: mux2ds #(32) mux_data_px2_0 (.dout (snpq_arbdp_data_px2[31:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 303, 1), nullptr)
      << "mux2ds at line 303";
  // line 309: dff_s #(1) ff_snpctl_rd_ptr_d1_3 (.din(snpctl_rd_ptr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 309, 1), nullptr)
      << "dff_s at line 309";
  // line 312: mux2ds #(32) mux_data_px2_1 (.dout (snpq_arbdp_data_px2[63:32]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 312, 1), nullptr)
      << "mux2ds at line 312";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
