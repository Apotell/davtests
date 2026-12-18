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
// Arguments: lsu_qdp2.v.hlc
// Source: tests/UtdSV/lsu_qdp2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuQdp2VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_qdp2.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuQdp2VTest, ReportsUnsupportedTypespec) {
  // line 299: clken_buf stb_dfq_byp0_clken(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 299, 1), nullptr)
      << "clken_buf at line 299";
  // line 313: dff_s #(83) stb_dfq_byp0_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 313, 1), nullptr)
      << "dff_s at line 313";
  // line 323: clken_buf stb_dfq_byp1_clken(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 323, 1), nullptr)
      << "clken_buf at line 323";
  // line 337: dff_s #(83) stb_dfq_byp1_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 337, 1), nullptr)
      << "dff_s at line 337";
  // line 347: clken_buf stb_dfq_byp2_clken(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 347, 1), nullptr)
      << "clken_buf at line 347";
  // line 361: dff_s #(83) stb_dfq_byp2_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 361, 1), nullptr)
      << "dff_s at line 361";
  // line 371: clken_buf stb_dfq_byp3_clken(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 371, 1), nullptr)
      << "clken_buf at line 371";
  // line 385: dff_s #(83) stb_dfq_byp3_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 385, 1), nullptr)
      << "dff_s at line 385";
  // line 393: mux4ds #(`STB_DFQ_VLD+1) stb_data_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 393, 1), nullptr)
      << "mux4ds at line 393";
  // line 470: clken_buf fwdpkt_clken(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 470, 1), nullptr)
      << "clken_buf at line 470";
  // line 484: dff_s #(108) fwdpkt_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 484, 1), nullptr)
      << "dff_s at line 484";
  // line 546: mux2ds #(`DFQ_WIDTH+1) dfq_st_data_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 546, 1), nullptr)
      << "mux2ds at line 546";
  // line 557: mux2ds #(`DFQ_WIDTH+1) dfq_byp_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 557, 1), nullptr)
      << "mux2ds at line 557";
  // line 605: clken_buf dfq_byp_ff_en_clken(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 605, 1), nullptr)
      << "clken_buf at line 605";
  // line 619: dff_s #(`DFQ_WIDTH) dfq_data_stg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 619, 1), nullptr)
      << "dff_s at line 619";
  // line 668: mux4ds #(14) invfld_lo_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 668, 1), nullptr)
      << "mux4ds at line 668";
  // line 692: mux4ds #(14) invfld_hi_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 692, 1), nullptr)
      << "mux4ds at line 692";
  // line 717: mux2ds #(14) invfld_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 717, 1), nullptr)
      << "mux2ds at line 717";
  // line 735: mux4ds #(14) st_dcfill_wrway_lo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 735, 1), nullptr)
      << "mux4ds at line 735";
  // line 759: mux4ds #(14) st_dcfill_wrway_hi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 759, 1), nullptr)
      << "mux4ds at line 759";
  // line 785: mux2ds #(14) st_dcfill_wrway_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 785, 1), nullptr)
      << "mux2ds at line 785";
  // line 804: mux4ds #(2) st_dcfill_wrway_sel_b54 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 804, 1), nullptr)
      << "mux4ds at line 804";
  // line 842: dff_s #(64) diagnstc_wr_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 842, 1), nullptr)
      << "dff_s at line 842";
  // line 849: mux2ds #(64) dcwr_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 849, 1), nullptr)
      << "mux2ds at line 849";
  // line 906: mux2ds #(128) dfq_pkt_src (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 906, 1), nullptr)
      << "mux2ds at line 906";
  // line 916: lsu_dc_parity_gen parity_gen (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lsu_dc_parity_gen"), 916, 1), nullptr)
      << "lsu_dc_parity_gen at line 916";
  // line 944: mux2ds #(16) dcache_wr_parity_mod_mux (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 944, 1), nullptr)
      << "mux2ds at line 944";
  // line 985: dff_s #(8) mbist_write_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 985, 1), nullptr)
      << "dff_s at line 985";
  // line 996: mux2ds #(64) misc_fill_data_e_mux (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 996, 1), nullptr)
      << "mux2ds at line 996";
  // line 1004: mux2ds #(144) lsu_dcache_fill_data_e_mux (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1004, 1), nullptr)
      << "mux2ds at line 1004";
  // line 1128: mux2ds #(64) half_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1128, 1), nullptr)
      << "mux2ds at line 1128";
  // line 1135: dff_s #(64) stgm_l2fd (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1135, 1), nullptr)
      << "dff_s at line 1135";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
