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
// Arguments: sctag_wbctl.v.hlc
// Source: tests/UtdSV/sctag_wbctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagWbctlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_wbctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagWbctlVTest, ReportsUnsupportedTypespec) {
  // line 263: dffrl_async #(1) reset_flop (.q(dbb_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 263, 2), nullptr)
      << "dffrl_async at line 263";
  // line 273: dff_s #(1) ff_arbctl_wbctl_inst_vld_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 273, 1), nullptr)
      << "dff_s at line 273";
  // line 280: dff_s #(1) ff_arbdp_inst_fb_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 280, 1), nullptr)
      << "dff_s at line 280";
  // line 287: dff_s #(1) ff_arbctl_wbctl_hit_off_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 287, 1), nullptr)
      << "dff_s at line 287";
  // line 294: dff_s #(1) ff_dram_sctag_wr_ack_d1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 294, 1), nullptr)
      << "dff_s at line 294";
  // line 329: dff_s #(8) ff_wbtag_write_wl_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 329, 1), nullptr)
      << "dff_s at line 329";
  // line 343: dff_s #(3) ff_enc_write_wl_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 343, 1), nullptr)
      << "dff_s at line 343";
  // line 367: dff_s #(1) ff_l2_bypass_mode_on_d1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 367, 1), nullptr)
      << "dff_s at line 367";
  // line 378: dff_s #(1) ff_wbtag_write_en_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 378, 1), nullptr)
      << "dff_s at line 378";
  // line 384: dff_s #(1) ff_wbtag_write_we_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 384, 1), nullptr)
      << "dff_s at line 384";
  // line 390: dff_s #(1) ff_wbtag_write_we_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 390, 1), nullptr)
      << "dff_s at line 390";
  // line 437: dffrl_s #(8) ff_wb_valid
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 437, 1), nullptr)
      << "dffrl_s at line 437";
  // line 456: dffrl_s #(8) ff_wb_acked
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 456, 1), nullptr)
      << "dffrl_s at line 456";
  // line 480: dff_s #(1) ff_bypass_en_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 480, 1), nullptr)
      << "dff_s at line 480";
  // line 499: dff_s #(8) ff_wb_cam_hit_vec_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 499, 1), nullptr)
      << "dff_s at line 499";
  // line 505: dff_s #(8) ff_wb_cam_hit_vec_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 505, 1), nullptr)
      << "dff_s at line 505";
  // line 515: dff_s #(1) ff_wbctl_hit_qual_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 515, 1), nullptr)
      << "dff_s at line 515";
  // line 521: dff_s #(1) ff_wbctl_hit_qual_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 521, 1), nullptr)
      << "dff_s at line 521";
  // line 546: dffe_s #(4) ff_mbid0
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 546, 1), nullptr)
      << "dffe_s at line 546";
  // line 553: dffe_s #(4) ff_mbid1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 553, 1), nullptr)
      << "dffe_s at line 553";
  // line 560: dffe_s #(4) ff_mbid2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 560, 1), nullptr)
      << "dffe_s at line 560";
  // line 567: dffe_s #(4) ff_mbid3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 567, 1), nullptr)
      << "dffe_s at line 567";
  // line 574: dffe_s #(4) ff_mbid4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 574, 1), nullptr)
      << "dffe_s at line 574";
  // line 581: dffe_s #(4) ff_mbid5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 581, 1), nullptr)
      << "dffe_s at line 581";
  // line 588: dffe_s #(4) ff_mbid6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 588, 1), nullptr)
      << "dffe_s at line 588";
  // line 595: dffe_s #(4) ff_mbid7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 595, 1), nullptr)
      << "dffe_s at line 595";
  // line 607: dffrl_s #(8) ff_wb_mbid_vld
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 607, 1), nullptr)
      << "dffrl_s at line 607";
  // line 616: dffrl_s #(1) ff_or_wb_mbid_vld
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 616, 1), nullptr)
      << "dffrl_s at line 616";
  // line 640: mux4ds #(4) mux_sel_mbid3t0
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 640, 1), nullptr)
      << "mux4ds at line 640";
  // line 647: mux4ds #(4) mux_sel_mbid7t4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 647, 1), nullptr)
      << "mux4ds at line 647";
  // line 654: mux2ds #(4) mux_sel_mbid7t0
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 654, 1), nullptr)
      << "mux2ds at line 654";
  // line 724: dff_s #(3) ff_state
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 724, 1), nullptr)
      << "dff_s at line 724";
  // line 736: dffrl_s #(1) ff_dram_req_pending
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 736, 1), nullptr)
      << "dffrl_s at line 736";
  // line 750: mux2ds #(4) mux_cycle_count_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 750, 1), nullptr)
      << "mux2ds at line 750";
  // line 755: dffrl_s #(4) ff_cycle_count
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 755, 1), nullptr)
      << "dffrl_s at line 755";
  // line 768: dffe_s #(8) ff_latched_wb_read_wl
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 768, 1), nullptr)
      << "dffe_s at line 768";
  // line 776: dffe_s #(1) ff_latched_wb_read_en
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 776, 1), nullptr)
      << "dffe_s at line 776";
  // line 784: dffe_s #(4) ff_latched_rdmad_read_wl
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 784, 1), nullptr)
      << "dffe_s at line 784";
  // line 792: dffe_s #(1) ff_latched_rdma_read_en
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 792, 1), nullptr)
      << "dffe_s at line 792";
  // line 802: dff_s #(1) ff_wbctl_wr_addr_sel
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 802, 1), nullptr)
      << "dff_s at line 802";
  // line 813: dff_s #(1) ff_wb_or_rdma_wr_req_en
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 813, 1), nullptr)
      << "dff_s at line 813";
  // line 825: dff_s #(1) ff_sctag_dram_wr_req
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 825, 1), nullptr)
      << "dff_s at line 825";
  // line 857: dff_s #(1) ff_sctag_scbuf_evict_en_r0_d1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 857, 1), nullptr)
      << "dff_s at line 857";
  // line 871: dff_s #(1) ff_sctag_jbi_wib_dequeue
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 871, 1), nullptr)
      << "dff_s at line 871";
  // line 881: mux2ds #(4) mux_pick_quad0_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 881, 1), nullptr)
      << "mux2ds at line 881";
  // line 886: mux2ds #(4) mux_pick_quad1_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 886, 1), nullptr)
      << "mux2ds at line 886";
  // line 911: mux3ds #(3) mux_quad_state_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 911, 1), nullptr)
      << "mux3ds at line 911";
  // line 917: dff_s #(3) ff_quad_state
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 917, 1), nullptr)
      << "dff_s at line 917";
  // line 930: mux3ds #(4) mux_quad0_state_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 930, 1), nullptr)
      << "mux3ds at line 930";
  // line 937: dff_s #(4) ff_quad0_state
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 937, 1), nullptr)
      << "dff_s at line 937";
  // line 950: mux3ds #(4) mux_quad1_state_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 950, 1), nullptr)
      << "mux3ds at line 950";
  // line 957: dff_s #(4) ff_quad1_state
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 957, 1), nullptr)
      << "dff_s at line 957";
  // line 969: mux3ds #(4) mux_quad2_state_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 969, 1), nullptr)
      << "mux3ds at line 969";
  // line 976: dff_s #(4) ff_quad2_state
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 976, 1), nullptr)
      << "dff_s at line 976";
  // line 1130: mux3ds #(4) mux_next_wb_count
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 1130, 1), nullptr)
      << "mux3ds at line 1130";
  // line 1136: dffrl_s #(4) ff_wb_count
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 1136, 1), nullptr)
      << "dffrl_s at line 1136";
  // line 1175: dffrl_s #(1) ff_wbctl_arbctl_full_px1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_s"), 1175, 1), nullptr)
      << "dffrl_s at line 1175";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
