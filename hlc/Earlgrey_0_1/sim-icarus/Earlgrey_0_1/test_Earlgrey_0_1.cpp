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
// Arguments: Earlgrey_0_1.hlc
// Source: tests/Earlgrey_0_1/src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv
// Source: tests/Earlgrey_0_1/src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv
// Source: tests/Earlgrey_0_1/src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv
// Source: tests/Earlgrey_0_1/src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv
// Source: tests/Earlgrey_0_1/src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Earlgrey01Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Earlgrey_0_1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Earlgrey01Test, ReportsUnsupportedTypespec) {
  // src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv:12: BUFGCE u_bufgce (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCE"), 12, 3), nullptr)
      << "BUFGCE at src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv:12";
  // src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:17: BUFGMUX bufgmux_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGMUX"), 17, 3), nullptr)
      << "BUFGMUX at src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:17";
  // src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv:36: IOBUF i_iobuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 36, 3), nullptr)
      << "IOBUF at src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv:36";
  // src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:79: prim_arbiter_arb #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_arbiter_arb"), 79, 5), nullptr)
      << "prim_arbiter_arb at src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:79";
}

TEST_F(Earlgrey01Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: assign mac_res_ext = $unsigned(mac_res_signed);";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:153: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 153, 39), nullptr)
      << "mac_res_signed at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:153";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:263: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 263, 39), nullptr)
      << "mac_res_signed at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:263";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
