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
// Arguments: fpu_rptr_groups.v.hlc
// Source: tests/UtdSV/fpu_rptr_groups.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuRptrGroupsVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_rptr_groups.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuRptrGroupsVTest, ReportsUnsupportedTypespec) {
  // line 305: fpu_bufrpt_grp32 i_inq_in1_add_buf1_hi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 305, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 305";
  // line 309: fpu_bufrpt_grp32 i_inq_in1_add_buf1_lo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 309, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 309";
  // line 313: fpu_bufrpt_grp32 i_inq_in1_mul_buf1_hi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 313, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 313";
  // line 317: fpu_bufrpt_grp32 i_inq_in1_mul_buf1_lo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 317, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 317";
  // line 321: fpu_bufrpt_grp64 i_inq_in1_div_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp64"), 321, 2), nullptr)
      << "fpu_bufrpt_grp64 at line 321";
  // line 327: fpu_bufrpt_grp32 i_inq_in2_add_buf1_hi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 327, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 327";
  // line 331: fpu_bufrpt_grp32 i_inq_in2_add_buf1_lo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 331, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 331";
  // line 335: fpu_bufrpt_grp32 i_inq_in2_mul_buf1_hi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 335, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 335";
  // line 339: fpu_bufrpt_grp32 i_inq_in2_mul_buf1_lo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 339, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 339";
  // line 343: fpu_bufrpt_grp64 i_inq_in2_div_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp64"), 343, 2), nullptr)
      << "fpu_bufrpt_grp64 at line 343";
  // line 349: fpu_bufrpt_grp32 i_inq_id_add_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 349, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 349";
  // line 386: fpu_bufrpt_grp32 i_inq_id_mul_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 386, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 386";
  // line 425: fpu_bufrpt_grp32 i_inq_id_div_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp32"), 425, 2), nullptr)
      << "fpu_bufrpt_grp32 at line 425";
  // line 461: fpu_bufrpt_grp4 i_ctu_tst_buf1_hi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 461, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 461";
  // line 472: fpu_bufrpt_grp4 i_ctu_tst_buf1_lo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 472, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 472";
  // line 482: fpu_bufrpt_grp4 i_cluster_cken_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 482, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 482";
  // line 492: fpu_bufrpt_grp4 i_se_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 492, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 492";
  // line 503: fpu_bufrpt_grp4 i_se_add_buf2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 503, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 503";
  // line 514: fpu_bufrpt_grp4 i_se_mul64_buf2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 514, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 514";
  // line 524: fpu_bufrpt_grp4 i_arst_l_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 524, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 524";
  // line 531: fpu_bufrpt_grp4 i_arst_l_buf2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 531, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 531";
  // line 543: fpu_bufrpt_grp4 i_fdiv_clken_l_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 543, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 543";
  // line 553: fpu_bufrpt_grp4 i_so_cluster_header_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 553, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 553";
  // line 561: fpu_bufrpt_grp4 i_si_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_bufrpt_grp4"), 561, 2), nullptr)
      << "fpu_bufrpt_grp4 at line 561";
  // line 569: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 569, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 569";
  // line 604: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 604, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 604";
  // line 639: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 639, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 639";
  // line 674: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 674, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 674";
  // line 703: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 703, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 703";
  // line 708: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 708, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 708";
  // line 713: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_6 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 713, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 713";
  // line 720: fpu_rptr_pcx_fpio_grp16 i_pcx_fpio_buf1_7 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_pcx_fpio_grp16"), 720, 2), nullptr)
      << "fpu_rptr_pcx_fpio_grp16 at line 720";
  // line 728: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 728, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 728";
  // line 764: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 764, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 764";
  // line 800: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 800, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 800";
  // line 836: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 836, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 836";
  // line 872: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 872, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 872";
  // line 908: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 908, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 908";
  // line 944: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_6 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 944, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 944";
  // line 980: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_7 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 980, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 980";
  // line 1016: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_8 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 1016, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 1016";
  // line 1052: fpu_rptr_fp_cpx_grp16 i_fp_cpx_buf1_9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_fp_cpx_grp16"), 1052, 2), nullptr)
      << "fpu_rptr_fp_cpx_grp16 at line 1052";
  // line 1081: fpu_rptr_inq i_inq_sram_din_buf1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_inq"), 1081, 2), nullptr)
      << "fpu_rptr_inq at line 1081";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
