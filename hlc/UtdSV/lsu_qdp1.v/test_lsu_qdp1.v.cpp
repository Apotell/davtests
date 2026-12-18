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
// Arguments: lsu_qdp1.v.hlc
// Source: tests/UtdSV/lsu_qdp1.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuQdp1VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_qdp1.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuQdp1VTest, ReportsUnsupportedTypespec) {
  // line 331: dff_s #(13) ff_ldst_va_g (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 331, 1), nullptr)
      << "dff_s at line 331";
  // line 361: clken_buf lmq0_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 361, 1), nullptr)
      << "clken_buf at line 361";
  // line 378: dff_s #(`LMQ_WIDTH) lmq0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 378, 1), nullptr)
      << "dff_s at line 378";
  // line 416: clken_buf lmq1_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 416, 1), nullptr)
      << "clken_buf at line 416";
  // line 434: dff_s #(`LMQ_WIDTH) lmq1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 434, 1), nullptr)
      << "dff_s at line 434";
  // line 466: clken_buf lmq2_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 466, 1), nullptr)
      << "clken_buf at line 466";
  // line 484: dff_s #(`LMQ_WIDTH) lmq2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 484, 1), nullptr)
      << "dff_s at line 484";
  // line 517: clken_buf lmq3_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 517, 1), nullptr)
      << "clken_buf at line 517";
  // line 535: dff_s #(`LMQ_WIDTH) lmq3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 535, 1), nullptr)
      << "dff_s at line 535";
  // line 559: mux4ds #(`LMQ_WIDTH) lmq_pthrd_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 559, 1), nullptr)
      << "mux4ds at line 559";
  // line 659: mux4ds #(42) lmq_dthrd_sel1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 659, 1), nullptr)
      << "mux4ds at line 659";
  // line 683: mux4ds #(7) lmq_dthrd_sel2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 683, 1), nullptr)
      << "mux4ds at line 683";
  // line 761: dff_s #(6) tag_parity_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 761, 1), nullptr)
      << "dff_s at line 761";
  // line 793: dff_s #(29) tag_stgm (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 793, 1), nullptr)
      << "dff_s at line 793";
  // line 812: dff_s #(64) rs3_stgm (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 812, 1), nullptr)
      << "dff_s at line 812";
  // line 823: dff_s #(64) rs3_stgg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 823, 1), nullptr)
      << "dff_s at line 823";
  // line 844: mux3ds #(8) mx_atm_byte_g_7_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 844, 1), nullptr)
      << "mux3ds at line 844";
  // line 859: mux3ds #(8) mx_atm_byte_g_15_8 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 859, 1), nullptr)
      << "mux3ds at line 859";
  // line 873: mux3ds #(8) mx_atm_byte_g_23_16 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 873, 1), nullptr)
      << "mux3ds at line 873";
  // line 887: mux3ds #(8) mx_atm_byte_g_31_24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 887, 1), nullptr)
      << "mux3ds at line 887";
  // line 901: mux3ds #(8) mx_atm_byte_g_39_32 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 901, 1), nullptr)
      << "mux3ds at line 901";
  // line 915: mux3ds #(8) mx_atm_byte_g_47_40(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 915, 1), nullptr)
      << "mux3ds at line 915";
  // line 929: mux3ds #(8) mx_atm_byte_g_55_48(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 929, 1), nullptr)
      << "mux3ds at line 929";
  // line 943: mux3ds #(8) mx_atm_byte_g_63_56 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 943, 1), nullptr)
      << "mux3ds at line 943";
  // line 979: mux3ds #(64) ldbyp0_ldxa_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 979, 1), nullptr)
      << "mux3ds at line 979";
  // line 1000: mux4ds #(64) ldbyp0_data_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1000, 1), nullptr)
      << "mux4ds at line 1000";
  // line 1015: mux2ds #(64) ldbyp0_fmx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1015, 1), nullptr)
      << "mux2ds at line 1015";
  // line 1034: clken_buf ldbyp0_data_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1034, 1), nullptr)
      << "clken_buf at line 1034";
  // line 1050: dff_s #(64) ldbyp0_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1050, 1), nullptr)
      << "dff_s at line 1050";
  // line 1070: mux3ds #(64) ldbyp1_ldxa_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 1070, 1), nullptr)
      << "mux3ds at line 1070";
  // line 1092: mux4ds #(64) ldbyp1_data_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1092, 1), nullptr)
      << "mux4ds at line 1092";
  // line 1106: mux2ds #(64) ldbyp1_fmx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1106, 1), nullptr)
      << "mux2ds at line 1106";
  // line 1125: clken_buf ldbyp1_data_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1125, 1), nullptr)
      << "clken_buf at line 1125";
  // line 1141: dff_s #(64) ldbyp1_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1141, 1), nullptr)
      << "dff_s at line 1141";
  // line 1158: mux3ds #(64) ldbyp2_data_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 1158, 1), nullptr)
      << "mux3ds at line 1158";
  // line 1180: mux4ds #(64) ldbyp2_ldxa_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1180, 1), nullptr)
      << "mux4ds at line 1180";
  // line 1194: mux2ds #(64) ldbyp2_fmx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1194, 1), nullptr)
      << "mux2ds at line 1194";
  // line 1213: clken_buf ldbyp2_data_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1213, 1), nullptr)
      << "clken_buf at line 1213";
  // line 1229: dff_s #(64) ldbyp2_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1229, 1), nullptr)
      << "dff_s at line 1229";
  // line 1246: mux3ds #(64) ldbyp3_data_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 1246, 1), nullptr)
      << "mux3ds at line 1246";
  // line 1268: mux4ds #(64) ldbyp3_ldxa_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1268, 1), nullptr)
      << "mux4ds at line 1268";
  // line 1282: mux2ds #(64) ldbyp3_fmx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1282, 1), nullptr)
      << "mux2ds at line 1282";
  // line 1301: clken_buf ldbyp3_data_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1301, 1), nullptr)
      << "clken_buf at line 1301";
  // line 1317: dff_s #(64) ldbyp3_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1317, 1), nullptr)
      << "dff_s at line 1317";
  // line 1332: mux4ds #(64) ld_byp_cas_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1332, 1), nullptr)
      << "mux4ds at line 1332";
  // line 1345: mux4ds #(64) tlb_st_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1345, 1), nullptr)
      << "mux4ds at line 1345";
  // line 1371: dff_s #(64) std_d1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1371, 1), nullptr)
      << "dff_s at line 1371";
  // line 1384: clken_buf asid_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1384, 1), nullptr)
      << "clken_buf at line 1384";
  // line 1400: dff_s #(48) ifu_std_d1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1400, 1), nullptr)
      << "dff_s at line 1400";
  // line 1448: mux4ds #(64) diag_st_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1448, 1), nullptr)
      << "mux4ds at line 1448";
  // line 1555: clken_buf cacherd_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1555, 1), nullptr)
      << "clken_buf at line 1555";
  // line 1565: mux2ds #(64) cacherd_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1565, 1), nullptr)
      << "mux2ds at line 1565";
  // line 1581: dff_s #(64) cachedata (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1581, 1), nullptr)
      << "dff_s at line 1581";
  // line 1608: mux3ds #(64) mx_fwd_full_pcxpkt (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 1608, 1), nullptr)
      << "mux3ds at line 1608";
  // line 1619: dff_s #(`PCX_WIDTH) ff_spu_lsu_ldst_pckt_d1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1619, 1), nullptr)
      << "dff_s at line 1619";
  // line 1630: mux3ds #(`PCX_WIDTH) mux_fwd_int_fp_pcx_pkt (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 1630, 1), nullptr)
      << "mux3ds at line 1630";
  // line 1683: mux4ds #(124) pcx_pkt_src (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1683, 1), nullptr)
      << "mux4ds at line 1683";
  // line 1714: dff_s #(124) pcx_xmit_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1714, 1), nullptr)
      << "dff_s at line 1714";
  // line 1725: dff_s #(9) stg_icindx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1725, 1), nullptr)
      << "dff_s at line 1725";
  // line 1742: clken_buf clkbf_va_wtchpt0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1742, 1), nullptr)
      << "clken_buf at line 1742";
  // line 1758: dff_s #(45) va_wtchpt0_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1758, 1), nullptr)
      << "dff_s at line 1758";
  // line 1772: clken_buf clkbf_va_wtchpt1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1772, 1), nullptr)
      << "clken_buf at line 1772";
  // line 1788: dff_s #(45) va_wtchpt1_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1788, 1), nullptr)
      << "dff_s at line 1788";
  // line 1802: clken_buf clkbf_va_wtchpt2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1802, 1), nullptr)
      << "clken_buf at line 1802";
  // line 1818: dff_s #(45) va_wtchpt2_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1818, 1), nullptr)
      << "dff_s at line 1818";
  // line 1832: clken_buf clkbf_va_wtchpt3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 1832, 1), nullptr)
      << "clken_buf at line 1832";
  // line 1848: dff_s #(45) va_wtchpt3_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1848, 1), nullptr)
      << "dff_s at line 1848";
  // line 1858: mux4ds #(45) va_wtchpt_mx_m (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1858, 1), nullptr)
      << "mux4ds at line 1858";
  // line 1870: mux4ds #(45) va_wtchpt_mx_g (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1870, 1), nullptr)
      << "mux4ds at line 1870";
  // line 1906: mux4ds #(64) ld_byp_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1906, 1), nullptr)
      << "mux4ds at line 1906";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
