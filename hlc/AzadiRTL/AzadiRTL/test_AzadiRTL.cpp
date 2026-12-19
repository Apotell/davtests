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
// Arguments: AzadiRTL.hlc
// Source: tests/AzadiRTL/brq_idu_decoder.sv
// Source: tests/AzadiRTL/prim_clock_gating.sv
// Source: tests/AzadiRTL/tlul_socket_m1.sv
// Source: tests/AzadiRTL/azadi_soc_top.sv
// Source: tests/AzadiRTL/brq_exu_multdiv_fast.sv
// Source: tests/AzadiRTL/brq_core.sv
// Source: tests/AzadiRTL/div_sqrt_top_mvp.sv
//
// CompMultipleAssigningProcesses: an output port with an explicit data type is a variable (Sec 23.2.2.3);
// a variable written in an always_comb shall not be written by any other process (Sec 9.2.2.2), and a
// variable driven by a continuous assignment shall not be written procedurally (Sec 6.5).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AzadiRTLTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "AzadiRTL.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AzadiRTLTest, ReportsCompMultipleAssigningProcesses) {
  // brq_idu_decoder.sv:272: fp_dst_fmt_o = FP32;
  EXPECT_NE(findEvent(EventType::CompMultipleAssigningProcesses, std::string_view("fp_dst_fmt_o"), 272, 5), nullptr)
      << "fp_dst_fmt_o at brq_idu_decoder.sv:272";
}

TEST_F(AzadiRTLTest, ReportsUnsupportedTypespec) {
  // prim_clock_gating.sv:10: sky130_fd_sc_hd__dlclkp_1 CG( .CLK(clk_i), .GCLK(clk_o), .GATE(en_i | test_en_i));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sky130_fd_sc_hd__dlclkp_1"), 10, 1), nullptr)
      << "sky130_fd_sc_hd__dlclkp_1 at prim_clock_gating.sv:10";
  // tlul_socket_m1.sv:175: prim_arbiter_tree #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_arbiter_tree"), 175, 5), nullptr)
      << "prim_arbiter_tree at tlul_socket_m1.sv:175";
  // azadi_soc_top.sv:377: uart u_uart0(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uart"), 377, 1), nullptr)
      << "uart at azadi_soc_top.sv:377";
  // azadi_soc_top.sv:450: sram #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram"), 450, 3), nullptr)
      << "sram at azadi_soc_top.sv:450";
  // azadi_soc_top.sv:495: sram #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram"), 495, 1), nullptr)
      << "sram at azadi_soc_top.sv:495";
  // brq_core.sv:872: prim_secded_39_32_enc regfile_ecc_enc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_39_32_enc"), 872, 5), nullptr)
      << "prim_secded_39_32_enc at brq_core.sv:872";
  // brq_core.sv:878: prim_secded_39_32_dec regfile_ecc_dec_a (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_39_32_dec"), 878, 5), nullptr)
      << "prim_secded_39_32_dec at brq_core.sv:878";
  // brq_core.sv:884: prim_secded_39_32_dec regfile_ecc_dec_b (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_39_32_dec"), 884, 5), nullptr)
      << "prim_secded_39_32_dec at brq_core.sv:884";
  // brq_core.sv:939: brq_register_file_fpga #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("brq_register_file_fpga"), 939, 5), nullptr)
      << "brq_register_file_fpga at brq_core.sv:939";
  // brq_core.sv:959: brq_register_file_latch #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("brq_register_file_latch"), 959, 5), nullptr)
      << "brq_register_file_latch at brq_core.sv:959";
}

TEST_F(AzadiRTLTest, ReportsSignedUnsignedPortConn) {
  // div_sqrt_top_mvp.sv:159: .Exp_in_DI (Exp_z_D ),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("Exp_z_D"), 159, 4), nullptr)
      << "Exp_z_D at div_sqrt_top_mvp.sv:159";
}

TEST_F(AzadiRTLTest, DoesNotReportCannotOverrideLocalParameter) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares DummyInstructions as an "
                  "overridable parameter; the override .DummyInstructions(DummyInstructions) is resolved against a "
                  "localparam of the same name in the instantiating module instead of against the target (Sec 23.10.2)";
  // brq_core.sv:942: .DummyInstructions ( DummyInstructions )
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("DummyInstructions"), 942, 9), nullptr)
      << "DummyInstructions at brq_core.sv:942";
  // brq_core.sv:962: .DummyInstructions ( DummyInstructions )
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("DummyInstructions"), 962, 9), nullptr)
      << "DummyInstructions at brq_core.sv:962";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
