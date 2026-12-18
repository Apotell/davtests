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
// Arguments: fpu_mul_ctl.v.hlc
// Source: tests/UtdSV/fpu_mul_ctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuMulCtlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_mul_ctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuMulCtlVTest, ReportsUnsupportedTypespec) {
  // line 460: dffrl_async #(1) dffrl_mul_ctl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 460, 1), nullptr)
      << "dffrl_async at line 460";
  // line 482: dffe_s #(1) i_mul_frac_in1_51 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 482, 1), nullptr)
      << "dffe_s at line 482";
  // line 494: dffe_s #(1) i_mul_frac_in1_54 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 494, 1), nullptr)
      << "dffe_s at line 494";
  // line 506: dffe_s #(1) i_mul_frac_in1_53_0_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 506, 1), nullptr)
      << "dffe_s at line 506";
  // line 518: dffe_s #(1) i_mul_frac_in1_50_0_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 518, 1), nullptr)
      << "dffe_s at line 518";
  // line 530: dffe_s #(1) i_mul_frac_in1_53_32_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 530, 1), nullptr)
      << "dffe_s at line 530";
  // line 542: dffe_s #(1) i_mul_exp_in1_exp_eq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 542, 1), nullptr)
      << "dffe_s at line 542";
  // line 554: dffe_s #(1) i_mul_exp_in1_exp_neq_ffs (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 554, 1), nullptr)
      << "dffe_s at line 554";
  // line 566: dffe_s #(1) i_mul_frac_in2_51 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 566, 1), nullptr)
      << "dffe_s at line 566";
  // line 578: dffe_s #(1) i_mul_frac_in2_54 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 578, 1), nullptr)
      << "dffe_s at line 578";
  // line 590: dffe_s #(1) i_mul_frac_in2_53_0_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 590, 1), nullptr)
      << "dffe_s at line 590";
  // line 602: dffe_s #(1) i_mul_frac_in2_50_0_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 602, 1), nullptr)
      << "dffe_s at line 602";
  // line 614: dffe_s #(1) i_mul_frac_in2_53_32_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 614, 1), nullptr)
      << "dffe_s at line 614";
  // line 626: dffe_s #(1) i_mul_exp_in2_exp_eq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 626, 1), nullptr)
      << "dffe_s at line 626";
  // line 638: dffe_s #(1) i_mul_exp_in2_exp_neq_ffs (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 638, 1), nullptr)
      << "dffe_s at line 638";
  // line 725: dffe_s #(1) i_m2stg_snan_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 725, 1), nullptr)
      << "dffe_s at line 725";
  // line 737: dffe_s #(1) i_m2stg_snan_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 737, 1), nullptr)
      << "dffe_s at line 737";
  // line 749: dffe_s #(1) i_m2stg_qnan_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 749, 1), nullptr)
      << "dffe_s at line 749";
  // line 761: dffe_s #(1) i_m2stg_qnan_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 761, 1), nullptr)
      << "dffe_s at line 761";
  // line 793: dffe_s #(1) i_m2stg_nan_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 793, 1), nullptr)
      << "dffe_s at line 793";
  // line 834: dffe_s #(1) i_m2stg_inf_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 834, 1), nullptr)
      << "dffe_s at line 834";
  // line 846: dffe_s #(1) i_m2stg_inf_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 846, 1), nullptr)
      << "dffe_s at line 846";
  // line 858: dffe_s #(1) i_m2stg_inf_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 858, 1), nullptr)
      << "dffe_s at line 858";
  // line 906: dffe_s #(1) i_m2stg_zero_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 906, 1), nullptr)
      << "dffe_s at line 906";
  // line 918: dffe_s #(1) i_m2stg_zero_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 918, 1), nullptr)
      << "dffe_s at line 918";
  // line 930: dffe_s #(1) i_m2stg_zero_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 930, 1), nullptr)
      << "dffe_s at line 930";
  // line 962: dff_s #(8) i_m1stg_op (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 962, 1), nullptr)
      << "dff_s at line 962";
  // line 976: dff_s #(1) i_m1stg_mul (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 976, 1), nullptr)
      << "dff_s at line 976";
  // line 987: dffe_s #(1) i_m1stg_sngop (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 987, 1), nullptr)
      << "dffe_s at line 987";
  // line 999: dffe_s #(4) i_m1stg_sngopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 999, 1), nullptr)
      << "dffe_s at line 999";
  // line 1011: dffe_s #(1) i_m1stg_dblop (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1011, 1), nullptr)
      << "dffe_s at line 1011";
  // line 1023: dffe_s #(4) i_m1stg_dblopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1023, 1), nullptr)
      << "dffe_s at line 1023";
  // line 1037: dffe_s #(1) i_m1stg_dblop_inv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1037, 1), nullptr)
      << "dffe_s at line 1037";
  // line 1049: dffe_s #(2) i_m1stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1049, 1), nullptr)
      << "dffe_s at line 1049";
  // line 1061: dffe_s #(5) i_m1stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1061, 1), nullptr)
      << "dffe_s at line 1061";
  // line 1097: dffre_s #(5) i_m2stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1097, 1), nullptr)
      << "dffre_s at line 1097";
  // line 1110: dffe_s #(2) i_m2stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1110, 1), nullptr)
      << "dffe_s at line 1110";
  // line 1122: dffe_s #(5) i_m2stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1122, 1), nullptr)
      << "dffe_s at line 1122";
  // line 1146: dffre_s #(4) i_m3astg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1146, 1), nullptr)
      << "dffre_s at line 1146";
  // line 1159: dffe_s #(2) i_m3astg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1159, 1), nullptr)
      << "dffe_s at line 1159";
  // line 1171: dffe_s #(5) i_m3astg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1171, 1), nullptr)
      << "dffe_s at line 1171";
  // line 1190: dffre_s #(4) i_m3bstg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1190, 1), nullptr)
      << "dffre_s at line 1190";
  // line 1203: dffe_s #(2) i_m3bstg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1203, 1), nullptr)
      << "dffe_s at line 1203";
  // line 1215: dffe_s #(5) i_m3bstg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1215, 1), nullptr)
      << "dffe_s at line 1215";
  // line 1234: dffre_s #(4) i_m3stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1234, 1), nullptr)
      << "dffre_s at line 1234";
  // line 1247: dffe_s #(2) i_m3stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1247, 1), nullptr)
      << "dffe_s at line 1247";
  // line 1259: dffe_s #(5) i_m3stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1259, 1), nullptr)
      << "dffe_s at line 1259";
  // line 1280: dffre_s #(4) i_m4stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1280, 1), nullptr)
      << "dffre_s at line 1280";
  // line 1293: dffe_s #(2) i_m4stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1293, 1), nullptr)
      << "dffe_s at line 1293";
  // line 1305: dffe_s #(5) i_m4stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1305, 1), nullptr)
      << "dffe_s at line 1305";
  // line 1327: dffre_s #(4) i_m5stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1327, 1), nullptr)
      << "dffre_s at line 1327";
  // line 1340: dffe_s #(2) i_m5stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1340, 1), nullptr)
      << "dffe_s at line 1340";
  // line 1352: dffe_s #(5) i_m5stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1352, 1), nullptr)
      << "dffe_s at line 1352";
  // line 1364: dffre_s #(1) i_m5stg_fmulda (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1364, 1), nullptr)
      << "dffre_s at line 1364";
  // line 1393: dffre_s #(3) i_m6stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1393, 1), nullptr)
      << "dffre_s at line 1393";
  // line 1419: dffe_s #(10) i_m6stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1419, 1), nullptr)
      << "dffe_s at line 1419";
  // line 1455: dffre_s #(1) i_mul_pipe_active (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1455, 1), nullptr)
      << "dffre_s at line 1455";
  // line 1481: dffe_s #(1) i_m1stg_sign1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1481, 1), nullptr)
      << "dffe_s at line 1481";
  // line 1493: dffe_s #(1) i_m1stg_sign2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1493, 1), nullptr)
      << "dffe_s at line 1493";
  // line 1514: dffe_s #(1) i_m2stg_sign1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1514, 1), nullptr)
      << "dffe_s at line 1514";
  // line 1526: dffe_s #(1) i_m2stg_sign2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1526, 1), nullptr)
      << "dffe_s at line 1526";
  // line 1540: dffe_s #(1) i_m2stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1540, 1), nullptr)
      << "dffe_s at line 1540";
  // line 1569: dffe_s #(1) i_m3astg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1569, 1), nullptr)
      << "dffe_s at line 1569";
  // line 1586: dffe_s #(1) i_m3astg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1586, 1), nullptr)
      << "dffe_s at line 1586";
  // line 1598: dffe_s #(1) i_m3astg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1598, 1), nullptr)
      << "dffe_s at line 1598";
  // line 1619: dffe_s #(1) i_m3bstg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1619, 1), nullptr)
      << "dffe_s at line 1619";
  // line 1631: dffe_s #(1) i_m3bstg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1631, 1), nullptr)
      << "dffe_s at line 1631";
  // line 1643: dffe_s #(1) i_m3bstg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1643, 1), nullptr)
      << "dffe_s at line 1643";
  // line 1664: dffe_s #(1) i_m3stg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1664, 1), nullptr)
      << "dffe_s at line 1664";
  // line 1676: dffe_s #(1) i_m3stg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1676, 1), nullptr)
      << "dffe_s at line 1676";
  // line 1688: dffe_s #(1) i_m3stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1688, 1), nullptr)
      << "dffe_s at line 1688";
  // line 1709: dffe_s #(1) i_m4stg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1709, 1), nullptr)
      << "dffe_s at line 1709";
  // line 1721: dffe_s #(1) i_m4stg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1721, 1), nullptr)
      << "dffe_s at line 1721";
  // line 1733: dffe_s #(1) i_m4stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1733, 1), nullptr)
      << "dffe_s at line 1733";
  // line 1754: dffe_s #(1) i_m5stg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1754, 1), nullptr)
      << "dffe_s at line 1754";
  // line 1766: dffe_s #(1) i_m5stg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1766, 1), nullptr)
      << "dffe_s at line 1766";
  // line 1778: dffe_s #(1) i_m5stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1778, 1), nullptr)
      << "dffe_s at line 1778";
  // line 1799: dffe_s #(1) i_mul_sign_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1799, 1), nullptr)
      << "dffe_s at line 1799";
  // line 1811: dffe_s #(1) i_mul_nv_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1811, 1), nullptr)
      << "dffe_s at line 1811";
  // line 1843: dffe_s #(1) i_mul_of_out_tmp1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1843, 1), nullptr)
      << "dffe_s at line 1843";
  // line 1855: dffe_s #(1) i_mul_of_out_tmp2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1855, 1), nullptr)
      << "dffe_s at line 1855";
  // line 1867: dffe_s #(1) i_mul_of_out_cout (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1867, 1), nullptr)
      << "dffe_s at line 1867";
  // line 1885: dffe_s #(1) i_mul_uf_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1885, 1), nullptr)
      << "dffe_s at line 1885";
  // line 1900: dffe_s #(1) i_mul_nx_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1900, 1), nullptr)
      << "dffe_s at line 1900";
  // line 2006: dffe_s #(6) i_m2stg_ld0_1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2006, 1), nullptr)
      << "dffe_s at line 2006";
  // line 2021: dffe_s #(6) i_m2stg_ld0_2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2021, 1), nullptr)
      << "dffe_s at line 2021";
  // line 2066: dffe_s #(7) i_m3astg_ld0_inv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2066, 1), nullptr)
      << "dffe_s at line 2066";
  // line 2087: dffe_s #(7) i_m3bstg_ld0_inv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2087, 1), nullptr)
      << "dffe_s at line 2087";
  // line 2108: dffe_s #(1) i_m4stg_expadd_eq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2108, 1), nullptr)
      << "dffe_s at line 2108";
  // line 2124: dffe_s #(1) i_m4stg_right_shift (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2124, 1), nullptr)
      << "dffe_s at line 2124";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
