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
// Arguments: fpu_add_ctl.v.hlc
// Source: tests/UtdSV/fpu_add_ctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuAddCtlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_add_ctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuAddCtlVTest, ReportsUnsupportedTypespec) {
  // line 680: dffrl_async #(1) dffrl_add_ctl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 680, 1), nullptr)
      << "dffrl_async at line 680";
  // line 699: dffe_s #(1) i_a1stg_in1_51 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 699, 1), nullptr)
      << "dffe_s at line 699";
  // line 711: dffe_s #(1) i_a1stg_in1_54 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 711, 1), nullptr)
      << "dffe_s at line 711";
  // line 723: dffe_s #(1) i_a1stg_in1_63 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 723, 1), nullptr)
      << "dffe_s at line 723";
  // line 735: dffe_s #(1) i_a1stg_in1_50_0_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 735, 1), nullptr)
      << "dffe_s at line 735";
  // line 747: dffe_s #(1) i_a1stg_in1_53_32_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 747, 1), nullptr)
      << "dffe_s at line 747";
  // line 759: dffe_s #(1) i_a1stg_in1_exp_eq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 759, 1), nullptr)
      << "dffe_s at line 759";
  // line 771: dffe_s #(1) i_a1stg_in1_exp_neq_ffs (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 771, 1), nullptr)
      << "dffe_s at line 771";
  // line 783: dffe_s #(1) i_a1stg_in2_51 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 783, 1), nullptr)
      << "dffe_s at line 783";
  // line 795: dffe_s #(1) i_a1stg_in2_54 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 795, 1), nullptr)
      << "dffe_s at line 795";
  // line 807: dffe_s #(1) i_a1stg_in2_63 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 807, 1), nullptr)
      << "dffe_s at line 807";
  // line 819: dffe_s #(1) i_a1stg_in2_50_0_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 819, 1), nullptr)
      << "dffe_s at line 819";
  // line 831: dffe_s #(1) i_a1stg_in2_53_32_neq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 831, 1), nullptr)
      << "dffe_s at line 831";
  // line 843: dffe_s #(1) i_a1stg_in2_exp_eq_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 843, 1), nullptr)
      << "dffe_s at line 843";
  // line 855: dffe_s #(1) i_a1stg_in2_exp_neq_ffs (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 855, 1), nullptr)
      << "dffe_s at line 855";
  // line 1059: dffre_s #(8) i_a1stg_op (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1059, 1), nullptr)
      << "dffre_s at line 1059";
  // line 1072: dffe_s #(1) i_a1stg_sngop (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1072, 1), nullptr)
      << "dffe_s at line 1072";
  // line 1084: dffe_s #(4) i_a1stg_sngopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1084, 1), nullptr)
      << "dffe_s at line 1084";
  // line 1096: dffe_s #(1) i_a1stg_dblop (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1096, 1), nullptr)
      << "dffe_s at line 1096";
  // line 1108: dffe_s #(4) i_a1stg_dblopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1108, 1), nullptr)
      << "dffe_s at line 1108";
  // line 1120: dffe_s #(2) i_a1stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1120, 1), nullptr)
      << "dffe_s at line 1120";
  // line 1132: dffe_s #(5) i_a1stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1132, 1), nullptr)
      << "dffe_s at line 1132";
  // line 1144: dffe_s #(2) i_a1stg_fcc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1144, 1), nullptr)
      << "dffe_s at line 1144";
  // line 1307: dffre_s #(31) i_a2stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1307, 1), nullptr)
      << "dffre_s at line 1307";
  // line 1321: dffe_s #(2) i_a2stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1321, 1), nullptr)
      << "dffe_s at line 1321";
  // line 1333: dffe_s #(5) i_a2stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1333, 1), nullptr)
      << "dffe_s at line 1333";
  // line 1345: dffe_s #(2) i_a2stg_fcc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1345, 1), nullptr)
      << "dffe_s at line 1345";
  // line 1386: dffre_s #(19) i_a3stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1386, 1), nullptr)
      << "dffre_s at line 1386";
  // line 1401: dffre_s #(2) i_a3stg_faddsubopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1401, 1), nullptr)
      << "dffre_s at line 1401";
  // line 1414: dffe_s #(2) i_a3stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1414, 1), nullptr)
      << "dffe_s at line 1414";
  // line 1426: dffe_s #(5) i_a3stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1426, 1), nullptr)
      << "dffe_s at line 1426";
  // line 1438: dffe_s #(2) i_a3stg_fcc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1438, 1), nullptr)
      << "dffe_s at line 1438";
  // line 1465: dffre_s #(18) i_a4stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1465, 1), nullptr)
      << "dffre_s at line 1465";
  // line 1485: dffe_s #(2) i_a4stg_rnd_mode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1485, 1), nullptr)
      << "dffe_s at line 1485";
  // line 1497: dffe_s #(2) i_a4stg_rnd_mode2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1497, 1), nullptr)
      << "dffe_s at line 1497";
  // line 1519: dffe_s #(10) i_a4stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1519, 1), nullptr)
      << "dffe_s at line 1519";
  // line 1531: dffe_s #(2) i_a4stg_fcc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1531, 1), nullptr)
      << "dffe_s at line 1531";
  // line 1563: dffre_s #(9) i_a5stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1563, 1), nullptr)
      << "dffre_s at line 1563";
  // line 1578: dffe_s #(10) i_a5stg_id (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1578, 1), nullptr)
      << "dffe_s at line 1578";
  // line 1611: dffre_s #(6) i_a6stg_opdec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1611, 1), nullptr)
      << "dffre_s at line 1611";
  // line 1631: dff_s #(10) i_add_id_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 1631, 1), nullptr)
      << "dff_s at line 1631";
  // line 1645: dffe_s #(2) i_add_fcc_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1645, 1), nullptr)
      << "dffe_s at line 1645";
  // line 1681: dffre_s #(1) i_add_pipe_active (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 1681, 1), nullptr)
      << "dffre_s at line 1681";
  // line 1713: dffe_s #(1) i_a2stg_sign1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1713, 1), nullptr)
      << "dffe_s at line 1713";
  // line 1725: dffe_s #(1) i_a2stg_sign2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1725, 1), nullptr)
      << "dffe_s at line 1725";
  // line 1737: dffe_s #(1) i_a2stg_sub (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1737, 1), nullptr)
      << "dffe_s at line 1737";
  // line 1749: dffe_s #(1) i_a2stg_in2_neq_in1_frac (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1749, 1), nullptr)
      << "dffe_s at line 1749";
  // line 1761: dffe_s #(1) i_a2stg_in2_gt_in1_frac (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1761, 1), nullptr)
      << "dffe_s at line 1761";
  // line 1773: dffe_s #(1) i_a2stg_in2_eq_in1_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1773, 1), nullptr)
      << "dffe_s at line 1773";
  // line 1785: dffe_s #(1) i_a2stg_in2_gt_in1_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1785, 1), nullptr)
      << "dffe_s at line 1785";
  // line 1797: dffe_s #(1) i_a2stg_nan_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1797, 1), nullptr)
      << "dffe_s at line 1797";
  // line 1809: dffe_s #(1) i_a2stg_nan_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1809, 1), nullptr)
      << "dffe_s at line 1809";
  // line 1821: dffe_s #(1) i_a2stg_snan_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1821, 1), nullptr)
      << "dffe_s at line 1821";
  // line 1833: dffe_s #(1) i_a2stg_qnan_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1833, 1), nullptr)
      << "dffe_s at line 1833";
  // line 1845: dffe_s #(1) i_a2stg_snan_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1845, 1), nullptr)
      << "dffe_s at line 1845";
  // line 1857: dffe_s #(1) i_a2stg_qnan_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1857, 1), nullptr)
      << "dffe_s at line 1857";
  // line 1869: dffe_s #(1) i_a2stg_2zero_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1869, 1), nullptr)
      << "dffe_s at line 1869";
  // line 1881: dffe_s #(1) i_a2stg_2inf_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1881, 1), nullptr)
      << "dffe_s at line 1881";
  // line 1941: dffe_s #(1) i_a3stg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1941, 1), nullptr)
      << "dffe_s at line 1941";
  // line 1967: dffe_s #(2) i_a3stg_cc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1967, 1), nullptr)
      << "dffe_s at line 1967";
  // line 1991: dffe_s #(1) i_a4stg_sign (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 1991, 1), nullptr)
      << "dffe_s at line 1991";
  // line 2003: dffe_s #(1) i_a4stg_sign2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2003, 1), nullptr)
      << "dffe_s at line 2003";
  // line 2015: dffe_s #(2) i_a4stg_cc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2015, 1), nullptr)
      << "dffe_s at line 2015";
  // line 2036: dffe_s #(1) i_add_sign_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2036, 1), nullptr)
      << "dffe_s at line 2036";
  // line 2051: dffe_s #(2) i_add_cc_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2051, 1), nullptr)
      << "dffe_s at line 2051";
  // line 2082: dffe_s #(1) i_a2stg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2082, 1), nullptr)
      << "dffe_s at line 2082";
  // line 2096: dffe_s #(1) i_a2stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2096, 1), nullptr)
      << "dffe_s at line 2096";
  // line 2125: dffe_s #(1) i_a3stg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2125, 1), nullptr)
      << "dffe_s at line 2125";
  // line 2137: dffe_s #(1) i_a3stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2137, 1), nullptr)
      << "dffe_s at line 2137";
  // line 2165: dffe_s #(1) i_a3stg_a2_expadd_11 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2165, 1), nullptr)
      << "dffe_s at line 2165";
  // line 2177: dffe_s #(1) i_a3stg_nx_tmp1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2177, 1), nullptr)
      << "dffe_s at line 2177";
  // line 2189: dffe_s #(1) i_a3stg_nx_tmp2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2189, 1), nullptr)
      << "dffe_s at line 2189";
  // line 2201: dffe_s #(1) i_a3stg_nx_tmp3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2201, 1), nullptr)
      << "dffe_s at line 2201";
  // line 2233: dffe_s #(1) i_a4stg_nv (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2233, 1), nullptr)
      << "dffe_s at line 2233";
  // line 2245: dffe_s #(1) i_a4stg_nv2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2245, 1), nullptr)
      << "dffe_s at line 2245";
  // line 2262: dffe_s #(1) i_a4stg_of_mask (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2262, 1), nullptr)
      << "dffe_s at line 2262";
  // line 2274: dffe_s #(1) i_a4stg_of_mask2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2274, 1), nullptr)
      << "dffe_s at line 2274";
  // line 2291: dffe_s #(1) i_a4stg_nx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2291, 1), nullptr)
      << "dffe_s at line 2291";
  // line 2303: dffe_s #(1) i_a4stg_nx2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2303, 1), nullptr)
      << "dffe_s at line 2303";
  // line 2324: dffe_s #(1) i_add_nv_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2324, 1), nullptr)
      << "dffe_s at line 2324";
  // line 2351: dffe_s #(1) i_add_of_out_tmp1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2351, 1), nullptr)
      << "dffe_s at line 2351";
  // line 2363: dffe_s #(1) i_add_of_out_tmp2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2363, 1), nullptr)
      << "dffe_s at line 2363";
  // line 2387: dffe_s #(1) i_add_uf_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2387, 1), nullptr)
      << "dffe_s at line 2387";
  // line 2409: dffe_s #(1) i_add_nx_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2409, 1), nullptr)
      << "dffe_s at line 2409";
  // line 2557: dffe_s #(1) i_a2stg_fracadd_frac2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 2557, 1), nullptr)
      << "dffe_s at line 2557";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
