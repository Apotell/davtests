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
// Arguments: sctag_snpctl.v.hlc
// Source: tests/UtdSV/sctag_snpctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagSnpctlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_snpctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagSnpctlVTest, ReportsUnsupportedTypespec) {
  // line 88: dffrl_async #(1) reset_flop (.q(dbb_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 88, 2), nullptr)
      << "dffrl_async at line 88";
  // line 169: dff_s #(1) ff_jbi_req_vld_s0 (.din(jbi_req_vld_buf), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 169, 1), nullptr)
      << "dff_s at line 169";
  // line 175: dffre_s #(1) ff_winv_rq_active_s2 (.din(snpdp_rq_winv_s1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 175, 1), nullptr)
      << "dffre_s at line 175";
  // line 187: mux2ds #(5) mux_snpiq_cnt (.dout (snpiq_cnt_in[4:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 187, 1), nullptr)
      << "mux2ds at line 187";
  // line 191: dffre_s #(5) ff_snpiq_cnt (.din(snpiq_cnt_in[4:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 191, 1), nullptr)
      << "dffre_s at line 191";
  // line 209: dffrl_s #(1) ff_wr_ptr (.q(wr_ptr), .din (wr_ptr_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 209, 1), nullptr)
      << "dffrl_s at line 209";
  // line 267: dff_s #(16) ff_rdmadata_wen_s2 (.din(rdmadata_wen_s1[15:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 267, 1), nullptr)
      << "dff_s at line 267";
  // line 270: dffre_s #(1) ff_winv_rq_active_s2_1 (.din(snpdp_rq_winv_s1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 270, 1), nullptr)
      << "dffre_s at line 270";
  // line 283: dff_s #(2) ff_rdmad_wr_entry_s2 (.din(rdmat_wr_entry_s1[1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 283, 1), nullptr)
      << "dff_s at line 283";
  // line 286: mux2ds #(2) mux_rdmad_wr_entry_s2 (.dout (rdmad_wr_wl_s2[1:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 286, 1), nullptr)
      << "mux2ds at line 286";
  // line 294: dffrl_s #(2) ff_rdmad_wr_entry_s2_d1 (.din(rdmad_wr_wl_s2[1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 294, 1), nullptr)
      << "dffrl_s at line 294";
  // line 316: dffrl_s #(2) ff_snp_valid (.q(snpq_valid[1:0]), .din (snpq_valid_in[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 316, 1), nullptr)
      << "dffrl_s at line 316";
  // line 335: dffrl_s #(1) ff_rd_ptr (.q(rd_ptr), .din (rd_ptr_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 335, 1), nullptr)
      << "dffrl_s at line 335";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
