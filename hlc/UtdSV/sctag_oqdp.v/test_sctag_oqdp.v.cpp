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
// Arguments: sctag_oqdp.v.hlc
// Source: tests/UtdSV/sctag_oqdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagOqdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_oqdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagOqdpVTest, ReportsUnsupportedTypespec) {
  // line 254: dff_s #(2) ff_arbdp_tid_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 254, 1), nullptr)
      << "dff_s at line 254";
  // line 261: mux2ds #(2) mux_tid_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 261, 1), nullptr)
      << "mux2ds at line 261";
  // line 267: dff_s #(2) ff_tid_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 267, 1), nullptr)
      << "dff_s at line 267";
  // line 278: dff_s #(1) ff_arbdp_nc_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 278, 1), nullptr)
      << "dff_s at line 278";
  // line 285: mux2ds #(1) mux_nc_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 285, 1), nullptr)
      << "mux2ds at line 285";
  // line 291: dff_s #(1) ff_nc_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 291, 1), nullptr)
      << "dff_s at line 291";
  // line 302: dff_s #(4) ff_rqtyp_rtn_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 302, 1), nullptr)
      << "dff_s at line 302";
  // line 325: dff_s #(2) ff_l1_way_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 325, 1), nullptr)
      << "dff_s at line 325";
  // line 332: mux2ds #(2) mux_l1_way_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 332, 1), nullptr)
      << "mux2ds at line 332";
  // line 346: mux2ds #(3) mux_buf_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 346, 1), nullptr)
      << "mux2ds at line 346";
  // line 352: dff_s #(3) ff_inval_buf_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 352, 1), nullptr)
      << "dff_s at line 352";
  // line 368: dff_s #(3) ff_ret_buf_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 368, 1), nullptr)
      << "dff_s at line 368";
  // line 379: dff_s #(3) ff_inst_cpuid_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 379, 1), nullptr)
      << "dff_s at line 379";
  // line 386: mux2ds #(3) mux_cpuid_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 386, 1), nullptr)
      << "mux2ds at line 386";
  // line 392: mux2ds #(3) int_diag_sel120to118
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 392, 1), nullptr)
      << "mux2ds at line 392";
  // line 397: dff_s #(3) ff_inval_data120to118_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 397, 1), nullptr)
      << "dff_s at line 397";
  // line 430: mux2ds #(3) mux_inval_way_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 430, 1), nullptr)
      << "mux2ds at line 430";
  // line 436: dff_s #(3) ff_inval_way_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 436, 1), nullptr)
      << "dff_s at line 436";
  // line 445: mux2ds #(3) mux_ret_way_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 445, 1), nullptr)
      << "mux2ds at line 445";
  // line 451: dff_s #(3) ff_ret_way_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 451, 1), nullptr)
      << "dff_s at line 451";
  // line 467: dff_s #(6) ff_inst_inval_index_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 467, 1), nullptr)
      << "dff_s at line 467";
  // line 474: mux2ds #(6) mux_inval_idx_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 474, 1), nullptr)
      << "mux2ds at line 474";
  // line 481: mux2ds #(6) int_diag_sel117to112
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 481, 1), nullptr)
      << "mux2ds at line 481";
  // line 487: dff_s #(6) ff_inval_data117to112_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 487, 1), nullptr)
      << "dff_s at line 487";
  // line 501: dff_s #(4) ff_hi_inval_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 501, 1), nullptr)
      << "dff_s at line 501";
  // line 508: mux2ds #(4) mux_cpx_hi_inval_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 508, 1), nullptr)
      << "mux2ds at line 508";
  // line 514: mux2ds #(4) int_diag_sel124to121
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 514, 1), nullptr)
      << "mux2ds at line 514";
  // line 519: dff_s #(4) ff_inval_data124to121_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 519, 1), nullptr)
      << "dff_s at line 519";
  // line 531: dff_s #(1) ff_rmo_c8 (.q (rmo_st_c8),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 531, 1), nullptr)
      << "dff_s at line 531";
  // line 537: mux2ds #(1) mux_cpx_rmo_c7 (.dout (cpx_rmo_c7),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 537, 1), nullptr)
      << "mux2ds at line 537";
  // line 542: mux2ds #(1) int_diag_sel125
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 542, 1), nullptr)
      << "mux2ds at line 542";
  // line 547: dff_s #(1) ff_inval_data125_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 547, 1), nullptr)
      << "dff_s at line 547";
  // line 573: dff_s #(3) ff_error_field_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 573, 1), nullptr)
      << "dff_s at line 573";
  // line 591: mux4ds #(39) mux_tmp_inv_data_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 591, 1), nullptr)
      << "mux4ds at line 591";
  // line 599: mux2ds #(64) mux_csr_sel
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 599, 1), nullptr)
      << "mux2ds at line 599";
  // line 605: mux2ds #(64) int_diag_sel63to0
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 605, 1), nullptr)
      << "mux2ds at line 605";
  // line 610: dff_s #(64) ff_inval_data63to0_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 610, 1), nullptr)
      << "dff_s at line 610";
  // line 622: mux2ds #(48) int_diag_sel111to64
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 622, 1), nullptr)
      << "mux2ds at line 622";
  // line 627: dff_s #(48) ff_inval_data111to64_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 627, 1), nullptr)
      << "dff_s at line 627";
  // line 648: mux2ds #(2) int_diag_sel127to126
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 648, 1), nullptr)
      << "mux2ds at line 648";
  // line 653: dff_s #(2) ff_inval_data127to126_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 653, 1), nullptr)
      << "dff_s at line 653";
  // line 666: dff_s #(1) ff_sel_inval_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 666, 1), nullptr)
      << "dff_s at line 666";
  // line 685: mux2ds #(`CPX_WIDTH-11) mux_oq_in_data_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 685, 1), nullptr)
      << "mux2ds at line 685";
  // line 692: dff_s #(`CPX_WIDTH) ff_data_rtn_d1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 692, 1), nullptr)
      << "dff_s at line 692";
  // line 700: mux2ds #(`CPX_WIDTH) mux_oqarray_dout
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 700, 1), nullptr)
      << "mux2ds at line 700";
  // line 708: dff_s #(`CPX_WIDTH) ff_eff_oqarray_dout_d1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 708, 1), nullptr)
      << "dff_s at line 708";
  // line 715: dff_s #(`CPX_WIDTH) ff_staged_cpx_packet_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 715, 1), nullptr)
      << "dff_s at line 715";
  // line 730: dff_s #(3) ff_out_mux1_sel_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 730, 1), nullptr)
      << "dff_s at line 730";
  // line 743: mux3ds #(`CPX_WIDTH) ff_tmp_cpx_data_ca
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 743, 1), nullptr)
      << "mux3ds at line 743";
  // line 750: dff_s #(3) ff_out_mux2_sel_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 750, 1), nullptr)
      << "dff_s at line 750";
  // line 762: mux3ds #(`CPX_WIDTH) ff_cpx_data_ca
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 762, 1), nullptr)
      << "mux3ds at line 762";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
