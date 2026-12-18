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
// Arguments: sparc_ffu_ctl_visctl.v.hlc
// Source: tests/UtdSV/sparc_ffu_ctl_visctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcFfuCtlVisctlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_ffu_ctl_visctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcFfuCtlVisctlVTest, ReportsUnsupportedTypespec) {
  // line 240: dff_s visop_e2m(.din(issue_visop_e), .clk(clk), .q(visop_m), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 240, 4), nullptr)
      << "dff_s at line 240";
  // line 241: dff_s visop_m2w(.din(visop_m), .clk(clk), .q(visop_w), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 241, 4), nullptr)
      << "dff_s at line 241";
  // line 242: dff_s visop_w2w2(.din(visop_w_vld), .clk(clk), .q(visop_w2), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 242, 4), nullptr)
      << "dff_s at line 242";
  // line 243: dff_s visop_w22w3(.din(visop_w2_vld), .clk(clk), .q(visop_w3), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 243, 4), nullptr)
      << "dff_s at line 243";
  // line 275: dff_s sub_dff(.din(opf[2]), .clk(clk), .q(ctl_vis_subtract), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 275, 4), nullptr)
      << "dff_s at line 275";
  // line 308: dff_s invert_rs1_dff(.din(invert_rs1_next), .clk(clk), .q(ctl_vis_log_invert_rs1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 308, 4), nullptr)
      << "dff_s at line 308";
  // line 310: dff_s invert_rs2_dff(.din(invert_rs2_next), .clk(clk), .q(ctl_vis_log_invert_rs2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 310, 4), nullptr)
      << "dff_s at line 310";
  // line 315: dff_s #(2) log_pass_dff(.din({log_pass_rs1_next,log_pass_rs2_next}), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 315, 4), nullptr)
      << "dff_s at line 315";
  // line 339: mux4ds #(6) curr_gsr_mux(.dout({gsr_rnd[2:0], gsr_align[2:0]}),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 339, 4), nullptr)
      << "mux4ds at line 339";
  // line 348: mux4ds #(6) gsr_e_mux(.dout({gsr_rnd_e[2:0], gsr_align_e[2:0]}),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 348, 4), nullptr)
      << "mux4ds at line 348";
  // line 357: dff_s #(43) gsr_e2m(.din({dp_ctl_gsr_mask_e[31:0],gsr_rnd_e[2:0],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 357, 4), nullptr)
      << "dff_s at line 357";
  // line 361: dff_s #(3) gsr_align_dff(.din(gsr_align[2:0]), .clk(clk), .q(gsr_align_d1[2:0]), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 361, 4), nullptr)
      << "dff_s at line 361";
  // line 364: dff_s #(2) fpu_rnd_dff(.din(fpu_rnd_next[1:0]), .clk(clk), .q(fpu_rnd[1:0]), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 364, 4), nullptr)
      << "dff_s at line 364";
  // line 373: dff_s gsr_addr_d2e(.din(gsr_addr_d), .clk(clk), .q(gsr_addr_e), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 373, 4), nullptr)
      << "dff_s at line 373";
  // line 379: dff_s wgsr_e2m(.din(wgsr_e), .clk(clk), .q(wgsr_m), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 379, 4), nullptr)
      << "dff_s at line 379";
  // line 380: dff_s wgsr_m2w(.din(wgsr_vld_m), .clk(clk), .q(wgsr_w), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 380, 4), nullptr)
      << "dff_s at line 380";
  // line 381: dff_s wgsr_w2w2(.din(wgsr_vld_w), .clk(clk), .q(wgsr_w2), .si(), .so(), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 381, 4), nullptr)
      << "dff_s at line 381";
  // line 420: mux3ds #(3) t0_rnd_mux(.dout(t0_gsr_rnd_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 420, 4), nullptr)
      << "mux3ds at line 420";
  // line 427: mux3ds #(3) t0_align_mux(.dout(t0_gsr_align_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 427, 4), nullptr)
      << "mux3ds at line 427";
  // line 434: mux3ds #(3) t1_rnd_mux(.dout(t1_gsr_rnd_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 434, 4), nullptr)
      << "mux3ds at line 434";
  // line 441: mux3ds #(3) t1_align_mux(.dout(t1_gsr_align_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 441, 4), nullptr)
      << "mux3ds at line 441";
  // line 448: mux3ds #(3) t2_rnd_mux(.dout(t2_gsr_rnd_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 448, 4), nullptr)
      << "mux3ds at line 448";
  // line 455: mux3ds #(3) t2_align_mux(.dout(t2_gsr_align_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 455, 4), nullptr)
      << "mux3ds at line 455";
  // line 462: mux3ds #(3) t3_rnd_mux(.dout(t3_gsr_rnd_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 462, 4), nullptr)
      << "mux3ds at line 462";
  // line 469: mux3ds #(3) t3_align_mux(.dout(t3_gsr_align_next[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 469, 4), nullptr)
      << "mux3ds at line 469";
  // line 478: dffr_s #(6) t0_gsr_dff(.din({t0_gsr_rnd_next[2:0], t0_gsr_align_next[2:0]}), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 478, 4), nullptr)
      << "dffr_s at line 478";
  // line 481: dffr_s #(6) t1_gsr_dff(.din({t1_gsr_rnd_next[2:0], t1_gsr_align_next[2:0]}), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 481, 4), nullptr)
      << "dffr_s at line 481";
  // line 484: dffr_s #(6) t2_gsr_dff(.din({t2_gsr_rnd_next[2:0], t2_gsr_align_next[2:0]}), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 484, 4), nullptr)
      << "dffr_s at line 484";
  // line 487: dffr_s #(6) t3_gsr_dff(.din({t3_gsr_rnd_next[2:0], t3_gsr_align_next[2:0]}), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 487, 4), nullptr)
      << "dffr_s at line 487";
  // line 491: dffre_s #(3) siam_rnd_dff(.din(ifu_ffu_rnd_e[2:0]), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 491, 4), nullptr)
      << "dffre_s at line 491";
  // line 494: dff_s #(3) align_offset_dff1(.din(exu_ffu_gsr_align_m[2:0]), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 494, 4), nullptr)
      << "dff_s at line 494";
  // line 496: dff_s #(3) align_offset_dff2(.din(wgsr_align_offset_w[2:0]), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 496, 4), nullptr)
      << "dff_s at line 496";
  // line 498: dff_s #(3) rnd_dff1(.din(exu_ffu_gsr_rnd_m[2:0]), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 498, 4), nullptr)
      << "dff_s at line 498";
  // line 500: dff_s #(3) rnd_dff2(.din(wgsr_rnd_w[2:0]), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 500, 4), nullptr)
      << "dff_s at line 500";
  // line 503: dff_s #(37) wsr_data_m2w(.din(wsr_data_m[36:0]), .clk(clk), .q(wsr_data_w[36:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 503, 4), nullptr)
      << "dff_s at line 503";
  // line 505: dff_s #(37) wsr_data_w2w2(.din(wsr_data_w[36:0]), .clk(clk), .q(ctl_dp_wsr_data_w2[36:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 505, 4), nullptr)
      << "dff_s at line 505";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
