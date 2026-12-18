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
// Arguments: tlu_misctl.v.hlc
// Source: tests/UtdSV/tlu_misctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TluMisctlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "tlu_misctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TluMisctlVTest, ReportsUnsupportedTypespec) {
  // line 206: dff_s #(`TSA_CCR_WIDTH) dff_tsa0_ccr_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 206, 1), nullptr)
      << "dff_s at line 206";
  // line 215: dff_s #(`TSA_CWP_WIDTH) dff_tsa0_cwp_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 215, 1), nullptr)
      << "dff_s at line 215";
  // line 224: dff_s #(`TLU_ASI_STATE_WIDTH) dff_lsu_asi_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 224, 1), nullptr)
      << "dff_s at line 224";
  // line 233: dff_s #(`TSA_PSTATE_WIDTH) dff_tsa0_pstate_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 233, 1), nullptr)
      << "dff_s at line 233";
  // line 242: dff_s #(`TSA_GLOBAL_WIDTH) dff_tsa0_gl_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 242, 1), nullptr)
      << "dff_s at line 242";
  // line 251: dff_s #(47) dff_tsa0_pc_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 251, 1), nullptr)
      << "dff_s at line 251";
  // line 260: dff_s #(`TSA_TTYPE_WIDTH) dff_tsa1_ttype_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 260, 1), nullptr)
      << "dff_s at line 260";
  // line 269: dff_s #(`TSA_HTSTATE_WIDTH) dff_tsa1_htstate_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 269, 1), nullptr)
      << "dff_s at line 269";
  // line 278: dff_s #(47) dff_tsa1_npc_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 278, 1), nullptr)
      << "dff_s at line 278";
  // line 301: dff_s #(`TLU_THRD_NUM) dff_thrd_sel_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 301, 1), nullptr)
      << "dff_s at line 301";
  // line 310: mux4ds #(`TSA_CWP_WIDTH) mux_trap_old_cwp_m(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 310, 1), nullptr)
      << "mux4ds at line 310";
  // line 346: dff_s dff_tsa_rd_vld_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 346, 1), nullptr)
      << "dff_s at line 346";
  // line 406: dffe_s #(`TSA_TTYPE_WIDTH) dffe_sscan_tt0_data (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 406, 1), nullptr)
      << "dffe_s at line 406";
  // line 416: dffe_s #(`TSA_TTYPE_WIDTH) dffe_sscan_tt1_data (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 416, 1), nullptr)
      << "dffe_s at line 416";
  // line 426: dffe_s #(`TSA_TTYPE_WIDTH) dffe_sscan_tt2_data (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 426, 1), nullptr)
      << "dffe_s at line 426";
  // line 436: dffe_s #(`TSA_TTYPE_WIDTH) dffe_sscan_tt3_data (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 436, 1), nullptr)
      << "dffe_s at line 436";
  // line 449: mux4ds #(`MISCTL_SSCAN_WIDTH) mx_sscan_test_data (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 449, 1), nullptr)
      << "mux4ds at line 449";
  // line 474: mux2ds #(49) mx_trap_pc_w1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 474, 1), nullptr)
      << "mux2ds at line 474";
  // line 482: dff_s #(49) dff_trap_pc_w2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 482, 1), nullptr)
      << "dff_s at line 482";
  // line 493: mux2ds #(49) mx_trap_npc_w1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 493, 1), nullptr)
      << "mux2ds at line 493";
  // line 501: dff_s #(49) dff_trap_npc_w2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 501, 1), nullptr)
      << "dff_s at line 501";
  // line 518: dff_s #(47) dff_tsa0_pc_w (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 518, 1), nullptr)
      << "dff_s at line 518";
  // line 527: dff_s #(49) dff_ifu_pc_w (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 527, 1), nullptr)
      << "dff_s at line 527";
  // line 536: mux3ds #(49) mux_pc_new_w (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 536, 1), nullptr)
      << "mux3ds at line 536";
  // line 553: dff_s #(47) dff_tsa1_npc_w (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 553, 1), nullptr)
      << "dff_s at line 553";
  // line 562: mux2ds #(49) mux_npc_new_w (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 562, 1), nullptr)
      << "mux2ds at line 562";
  // line 579: dffr_s dffr_tlu_exu_pic_onebelow_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 579, 1), nullptr)
      << "dffr_s at line 579";
  // line 589: dffr_s dffr_tlu_exu_pic_twobelow_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 589, 1), nullptr)
      << "dffr_s at line 589";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
