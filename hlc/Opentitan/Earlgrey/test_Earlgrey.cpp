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
// Arguments: Earlgrey.hlc
// Source: tests/Opentitan/hw/vendor/lowrisc_ibex/rtl/ibex_multdiv_fast.sv
// Source: tests/Opentitan/hw/vendor/lowrisc_ibex/rtl/ibex_alu.sv
// Source: tests/Opentitan/hw/ip/prim/rtl/prim_sram_arbiter.sv
// Source: tests/Opentitan/hw/ip/prim_xilinx/rtl/prim_xilinx_clock_gating.sv
// Source: tests/Opentitan/hw/ip/prim_xilinx/rtl/prim_xilinx_clock_mux2.sv
// Source: tests/Opentitan/hw/top_earlgrey/rtl/clkgen_xil7series.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class EarlgreyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Earlgrey.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EarlgreyTest, ReportsUnsupportedTypespec) {
  // hw/ip/prim/rtl/prim_sram_arbiter.sv:77: prim_arbiter_arb #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_arbiter_arb"), 77, 5), nullptr)
      << "prim_arbiter_arb at hw/ip/prim/rtl/prim_sram_arbiter.sv:77";
  // hw/ip/prim_xilinx/rtl/prim_xilinx_clock_gating.sv:12: BUFGCE u_bufgce (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCE"), 12, 3), nullptr)
      << "BUFGCE at hw/ip/prim_xilinx/rtl/prim_xilinx_clock_gating.sv:12";
  // hw/ip/prim_xilinx/rtl/prim_xilinx_clock_mux2.sv:15: BUFGMUX bufgmux_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGMUX"), 15, 3), nullptr)
      << "BUFGMUX at hw/ip/prim_xilinx/rtl/prim_xilinx_clock_mux2.sv:15";
  // hw/top_earlgrey/rtl/clkgen_xil7series.sv:22: IBUF io_clk_ibuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 22, 3), nullptr)
      << "IBUF at hw/top_earlgrey/rtl/clkgen_xil7series.sv:22";
  // hw/top_earlgrey/rtl/clkgen_xil7series.sv:27: PLLE2_ADV #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("PLLE2_ADV"), 27, 3), nullptr)
      << "PLLE2_ADV at hw/top_earlgrey/rtl/clkgen_xil7series.sv:27";
  // hw/top_earlgrey/rtl/clkgen_xil7series.sv:70: BUFG clk_fb_bufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 70, 3), nullptr)
      << "BUFG at hw/top_earlgrey/rtl/clkgen_xil7series.sv:70";
  // hw/top_earlgrey/rtl/clkgen_xil7series.sv:75: BUFG clk_50_bufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 75, 3), nullptr)
      << "BUFG at hw/top_earlgrey/rtl/clkgen_xil7series.sv:75";
  // hw/top_earlgrey/rtl/clkgen_xil7series.sv:80: BUFG clk_48_bufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 80, 3), nullptr)
      << "BUFG at hw/top_earlgrey/rtl/clkgen_xil7series.sv:80";
}

TEST_F(EarlgreyTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: assign mac_res_ext = $unsigned(mac_res_signed);";
  // hw/vendor/lowrisc_ibex/rtl/ibex_multdiv_fast.sv:116: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 116, 37), nullptr)
      << "mac_res_signed at hw/vendor/lowrisc_ibex/rtl/ibex_multdiv_fast.sv:116";
}

TEST_F(EarlgreyTest, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign shift_right_result_ext = "
                  "$unsigned(shift_right_result_signed);";
  // hw/vendor/lowrisc_ibex/rtl/ibex_alu.sv:106: assign shift_right_result_ext = $unsigned(shift_right_result_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("shift_right_result_signed"), 106, 48),
            nullptr)
      << "shift_right_result_signed at hw/vendor/lowrisc_ibex/rtl/ibex_alu.sv:106";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
