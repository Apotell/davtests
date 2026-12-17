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
// Arguments: IncompTitan.hlc
// Source: tests/IncompTitan/src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv
// Source: tests/IncompTitan/src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv
// Source: tests/IncompTitan/src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv
// Source: tests/IncompTitan/src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IncompTitanTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IncompTitan.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IncompTitanTest, ReportsUnsupportedTypespec) {
  // src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:22: BUFGMUX bufgmux_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGMUX"), 22, 5), nullptr)
      << "BUFGMUX at src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:22";
  // src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv:70: IOBUF i_iobuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 70, 5), nullptr)
      << "IOBUF at src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv:70";
  // src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:241: rv_plic_gateway #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rv_plic_gateway"), 241, 3), nullptr)
      << "rv_plic_gateway at src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:241";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:27: IBUFG io_clk_ibufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUFG"), 27, 3), nullptr)
      << "IBUFG at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:27";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:33: IBUF io_rst_ibuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 33, 3), nullptr)
      << "IBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:33";
  // Sampled: 13 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
