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
// Arguments: scbuf_evict.v.hlc
// Source: tests/UtdSV/scbuf_evict.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ScbufEvictVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "scbuf_evict.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ScbufEvictVTest, ReportsUnsupportedTypespec) {
  // line 172: dffrl_async #(1) reset_flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 172, 1), nullptr)
      << "dffrl_async at line 172";
  // line 186: dff_s #(39) ff_jbi_sctag_req_ecc_s3 (.din(jbi_sctag_req_ecc_s2[38:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 186, 1), nullptr)
      << "dff_s at line 186";
  // line 194: dff_s #(1) ff_sctag_scbuf_wbwr_wen_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 194, 1), nullptr)
      << "dff_s at line 194";
  // line 199: dff_s #(1) ff_sctag_scbuf_wbwr_wen_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 199, 1), nullptr)
      << "dff_s at line 199";
  // line 209: dff_s #(3) ff_sctag_scbuf_wbwr_wl_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 209, 1), nullptr)
      << "dff_s at line 209";
  // line 214: dff_s #(3) ff_sctag_scbuf_wbwr_wl_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 214, 1), nullptr)
      << "dff_s at line 214";
  // line 225: dff_s #(3) ff_sctag_scbuf_wbrd_wl_r1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 225, 1), nullptr)
      << "dff_s at line 225";
  // line 237: dff_s #(2) ff_sctag_scbuf_rdma_rdwl_r1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 237, 1), nullptr)
      << "dff_s at line 237";
  // line 247: dff_s #(16) ff_sctag_scbuf_rdma_wren_s3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 247, 1), nullptr)
      << "dff_s at line 247";
  // line 270: dff_s #(2) ff_sctag_scbuf_rdma_wrwl_s3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 270, 1), nullptr)
      << "dff_s at line 270";
  // line 283: dff_s #(1) ff_sctag_scbuf_wbrd_en_r1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 283, 1), nullptr)
      << "dff_s at line 283";
  // line 293: mux2ds #(1) mux_wbrd_en_r1_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 293, 1), nullptr)
      << "mux2ds at line 293";
  // line 297: dff_s #(1) ff_sctag_scbuf_wbrd_en_r2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 297, 1), nullptr)
      << "dff_s at line 297";
  // line 303: dff_s #(1) ff_sctag_scbuf_rdma_rden_r1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 303, 1), nullptr)
      << "dff_s at line 303";
  // line 313: dff_s #(1) ff_sctag_scbuf_rdma_rden_r2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 313, 1), nullptr)
      << "dff_s at line 313";
  // line 318: dff_s #(1) ff_sctag_scbuf_rdma_rden_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 318, 1), nullptr)
      << "dff_s at line 318";
  // line 324: dffrl_s #(1) ff_array_rd_ptr
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 324, 1), nullptr)
      << "dffrl_s at line 324";
  // line 333: clken_buf clk_buf_r2 (.clk(en_clk_r2), .rclk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 333, 1), nullptr)
      << "clken_buf at line 333";
  // line 335: clken_buf clk_buf_r3 (.clk(en_clk_r3), .rclk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 335, 1), nullptr)
      << "clken_buf at line 335";
  // line 338: mux2ds #(624) mux_wb_rdma_mux_out
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 338, 1), nullptr)
      << "mux2ds at line 338";
  // line 342: dff_s #(624) ff_wb_array_dout_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 342, 1), nullptr)
      << "dff_s at line 342";
  // line 351: dff_s #(1) ff_sctag_scbuf_evict_en_r1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 351, 1), nullptr)
      << "dff_s at line 351";
  // line 356: dff_s #(1) ff_sctag_scbuf_evict_en_r2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 356, 1), nullptr)
      << "dff_s at line 356";
  // line 361: dff_s #(1) ff_sctag_scbuf_evict_en_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 361, 1), nullptr)
      << "dff_s at line 361";
  // line 366: dff_s #(1) ff_sctag_scbuf_evict_en_r4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 366, 1), nullptr)
      << "dff_s at line 366";
  // line 371: dff_s #(1) ff_sctag_scbuf_evict_en_r5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 371, 1), nullptr)
      << "dff_s at line 371";
  // line 378: dff_s #(3) ff_ev_dword_r1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 378, 1), nullptr)
      << "dff_s at line 378";
  // line 383: dff_s #(3) ff_ev_dword_r2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 383, 1), nullptr)
      << "dff_s at line 383";
  // line 388: dff_s #(3) ff_ev_dword_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 388, 1), nullptr)
      << "dff_s at line 388";
  // line 399: mux4ds #(78) mux_wb_array_dout_1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 399, 1), nullptr)
      << "mux4ds at line 399";
  // line 406: mux4ds #(78) mux_wb_array_dout_2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 406, 1), nullptr)
      << "mux4ds at line 406";
  // line 413: mux2ds #(78) mux_wb_array_dout_8t1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 413, 1), nullptr)
      << "mux2ds at line 413";
  // line 418: dff_s #(78) ff_wb_array_dout_r4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 418, 1), nullptr)
      << "dff_s at line 418";
  // line 427: zzecc_sctag_ecc39 u_ecctree_39b_1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 427, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 427";
  // line 435: zzecc_sctag_ecc39 u_ecctree_39b_2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 435, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 435";
  // line 455: dff_s #(64) ff_wb_array_dout_r5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 455, 1), nullptr)
      << "dff_s at line 455";
  // line 461: dff_s #(1) ff_evict_uncorr_err_r5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 461, 1), nullptr)
      << "dff_s at line 461";
  // line 467: dff_s #(1) ff_evict_uncorr_err_unqual_r5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 467, 1), nullptr)
      << "dff_s at line 467";
  // line 473: dff_s #(1) ff_evict_corr_err_r5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 473, 1), nullptr)
      << "dff_s at line 473";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
