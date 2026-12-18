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
// Arguments: sparc_exu_ecc.v.hlc
// Source: tests/UtdSV/sparc_exu_ecc.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcExuEccVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_exu_ecc.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcExuEccVTest, ReportsUnsupportedTypespec) {
  // line 92: dff_s #(8) rs1_ecc_d2e(.din(byp_ecc_rs1_synd_d[7:0]), .clk(clk), .q(rs1_ecc_e[7:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 92, 4), nullptr) << "dff_s at line 92";
  // line 94: dff_s #(8) rs2_ecc_d2e(.din(byp_ecc_rs2_synd_d[7:0]), .clk(clk), .q(rs2_ecc_e[7:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 94, 4), nullptr) << "dff_s at line 94";
  // line 96: dff_s #(8) rs3_ecc_d2e(.din(byp_ecc_rs3_synd_d[7:0]), .clk(clk), .q(rs3_ecc_e[7:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 96, 4), nullptr) << "dff_s at line 96";
  // line 100: zzecc_exu_chkecc2 chk_rs1(.d(byp_ecc_rcc_data_e[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_exu_chkecc2"), 100, 4), nullptr)
      << "zzecc_exu_chkecc2 at line 100";
  // line 105: zzecc_exu_chkecc2 chk_rs2(.d(byp_alu_rs2_data_e[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_exu_chkecc2"), 105, 4), nullptr)
      << "zzecc_exu_chkecc2 at line 105";
  // line 110: zzecc_exu_chkecc2 chk_rs3(.d(byp_ecc_rs3_data_e[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_exu_chkecc2"), 110, 4), nullptr)
      << "zzecc_exu_chkecc2 at line 110";
  // line 117: dff_s #(7) rs1_err_e2m(.din(rs1_err_e[6:0]), .clk(clk), .q(rs1_err_m[6:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 117, 4), nullptr)
      << "dff_s at line 117";
  // line 119: dff_s #(7) rs2_err_e2m(.din(rs2_err_e[6:0]), .clk(clk), .q(rs2_err_m[6:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 119, 4), nullptr)
      << "dff_s at line 119";
  // line 121: dff_s #(7) rs3o_err_e2m(.din(rs3_err_e[6:0]), .clk(clk), .q(rs3_err_m[6:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 121, 4), nullptr)
      << "dff_s at line 121";
  // line 125: dff_s #(64) rs1_data_e2m(.din(byp_ecc_rcc_data_e[63:0]), .clk(clk), .q(byp_ecc_rcc_data_m[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 125, 4), nullptr)
      << "dff_s at line 125";
  // line 127: dff_s #(64) rs2_data_e2m(.din(byp_alu_rs2_data_e[63:0]), .clk(clk), .q(byp_alu_rs2_data_m[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 127, 4), nullptr)
      << "dff_s at line 127";
  // line 129: dff_s #(64) rs3_data_e2m(.din(byp_ecc_rs3_data_e[63:0]), .clk(clk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 129, 4), nullptr)
      << "dff_s at line 129";
  // line 137: mux3ds #(7) syn_mux(.dout(err_m[6:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 137, 4), nullptr)
      << "mux3ds at line 137";
  // line 144: mux3ds #(64) data_m_mux(.dout(ecc_datain_m[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 144, 4), nullptr)
      << "mux3ds at line 144";
  // line 152: mux3ds #(7) syn_log_mux(.dout(exu_ifu_err_synd_m[6:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 152, 4), nullptr)
      << "mux3ds at line 152";
  // line 160: sparc_exu_ecc_dec decode(.e (error_data_m[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sparc_exu_ecc_dec"), 160, 4), nullptr)
      << "sparc_exu_ecc_dec at line 160";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
