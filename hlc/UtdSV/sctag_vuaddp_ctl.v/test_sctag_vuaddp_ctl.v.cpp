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
// Arguments: sctag_vuaddp_ctl.v.hlc
// Source: tests/UtdSV/sctag_vuaddp_ctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagVuaddpCtlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_vuaddp_ctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagVuaddpCtlVTest, ReportsUnsupportedTypespec) {
  // line 168: dff_s #(1) ff_vuadctl_no_bypass_c1 (.din(vuadctl_no_bypass_px2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 168, 2), nullptr)
      << "dff_s at line 168";
  // line 204: dff_s #(1) ff_vuad_sel_c2_d1 (.din(vuad_sel_c2), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 204, 2), nullptr)
      << "dff_s at line 204";
  // line 208: dff_s #(1) ff_vuad_sel_wr_d1 (.din(vuad_sel_wr), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 208, 2), nullptr)
      << "dff_s at line 208";
  // line 212: dff_s #(1) ff_vuad_tagdp_sel_c2_d1 (.din(vuad_sel_c2), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 212, 2), nullptr)
      << "dff_s at line 212";
  // line 222: dff_s #(1) ff_inst_int_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 222, 1), nullptr)
      << "dff_s at line 222";
  // line 227: dff_s #(1) ff_inst_int_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 227, 1), nullptr)
      << "dff_s at line 227";
  // line 232: dff_s #(1) ff_wr64_inst_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 232, 1), nullptr)
      << "dff_s at line 232";
  // line 238: dff_s #(1) ff_arbctl_acc_vd_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 238, 1), nullptr)
      << "dff_s at line 238";
  // line 243: dff_s #(1) ff_arbctl_acc_ua_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 243, 1), nullptr)
      << "dff_s at line 243";
  // line 249: dff_s #(1) ff_inst_vld_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 249, 1), nullptr)
      << "dff_s at line 249";
  // line 254: dff_s #(1) ff_inst_vld_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 254, 1), nullptr)
      << "dff_s at line 254";
  // line 259: dff_s #(1) ff_inst_vld_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
  // line 265: dff_s #(1) ff_arbctl_inst_diag_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 265, 1), nullptr)
      << "dff_s at line 265";
  // line 269: dff_s #(1) ff_arbctl_inst_diag_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 269, 1), nullptr)
      << "dff_s at line 269";
  // line 273: dff_s #(1) ff_arbctl_inst_diag_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 273, 1), nullptr)
      << "dff_s at line 273";
  // line 283: mux2ds #(10) mux_idx_c3 (.dout (vuad_acc_idx_c3[9:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 283, 1), nullptr)
      << "mux2ds at line 283";
  // line 289: dff_s #(10) ff_mux_idx_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 289, 1), nullptr)
      << "dff_s at line 289";
  // line 307: dff_s #(1) ff_l2_bypass_mode_on_d1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 307, 1), nullptr)
      << "dff_s at line 307";
  // line 325: dff_s #(1) ff_bistordiag_wr_vd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 325, 1), nullptr)
      << "dff_s at line 325";
  // line 343: dff_s #(1) ff_bistordiag_wr_ua_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 343, 1), nullptr)
      << "dff_s at line 343";
  // line 352: dff_s #(1) ff_vuad_array_wr_en0_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 352, 1), nullptr)
      << "dff_s at line 352";
  // line 357: dff_s #(1) ff_vuad_array_wr_en1_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 357, 1), nullptr)
      << "dff_s at line 357";
  // line 362: dff_s #(1) ff_vuad_array_wr_en0_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 362, 1), nullptr)
      << "dff_s at line 362";
  // line 367: dff_s #(1) ff_vuad_array_wr_en1_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 367, 1), nullptr)
      << "dff_s at line 367";
  // line 372: dff_s #(1) ff_vuad_array_wr_en0_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 372, 1), nullptr)
      << "dff_s at line 372";
  // line 377: dff_s #(1) ff_vuad_array_wr_en1_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 377, 1), nullptr)
      << "dff_s at line 377";
  // line 392: dff_s #(1) ff_inst_int_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 392, 1), nullptr)
      << "dff_s at line 392";
  // line 397: dff_s #(1) ff_inst_int_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 397, 1), nullptr)
      << "dff_s at line 397";
  // line 411: dff_s #(1) ff_vuad_error_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 411, 1), nullptr)
      << "dff_s at line 411";
  // line 416: dff_s #(1) ff_vuad_error_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 416, 1), nullptr)
      << "dff_s at line 416";
  // line 421: dff_s #(1) ff_vuad_error_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 421, 1), nullptr)
      << "dff_s at line 421";
  // line 426: dff_s #(1) ff_vuad_error_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 426, 1), nullptr)
      << "dff_s at line 426";
  // line 500: dff_s #(12) ff_fill_way_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 500, 1), nullptr)
      << "dff_s at line 500";
  // line 520: dff_s #(1) ff_alloc_set_cond_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 520, 1), nullptr)
      << "dff_s at line 520";
  // line 525: dff_s #(1) ff_alloc_rst_cond_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 525, 1), nullptr)
      << "dff_s at line 525";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
