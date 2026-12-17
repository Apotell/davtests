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
// Arguments: Earlgrey_Verilator_01_05_21.hlc
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_dv_dv_macros_0/dv_macros.svh
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_prim_xilinx_clock_buf_0/rtl/prim_xilinx_clock_buf.sv
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv
// Source: tests/Earlgrey_Verilator_01_05_21/src/lowrisc_ip_otp_ctrl_0.1/rtl/otp_ctrl.sv
//
// CmdMinusArgIgnored: the command-line option belongs to another tool and is ignored.
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).
// CompIllegalNetDataType: an input port without a port kind defaults to a net (Sec 23.2.2.3), and the
// data type of a net shall be a 4-state type (Sec 6.7.1); bit is 2-state.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class EarlgreyVerilator010521Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Earlgrey_Verilator_01_05_21.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EarlgreyVerilator010521Test, ReportsCmdMinusArgIgnored) {
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("--cc")), nullptr) << "--cc on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("-CFLAGS")), nullptr)
      << "-CFLAGS on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_lint_comportable_0.1/tools/verilator/comportable.vlt")),
            nullptr)
      << "../src/lowrisc_lint_comportable_0.1/tools/verilator/comportable.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_lint_common_0.1/tools/verilator/common.vlt")),
            nullptr)
      << "../src/lowrisc_lint_common_0.1/tools/verilator/common.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_otbn_tracer_0/lint/otbn_tracer_waivers.vlt")),
            nullptr)
      << "../src/lowrisc_ip_otbn_tracer_0/lint/otbn_tracer_waivers.vlt on the command line";
  // Sampled: 71 more reports of this diagnostic are not checked here.
}

TEST_F(EarlgreyVerilator010521Test, ReportsPpMacroUnusedArgument) {
  // src/lowrisc_dv_dv_macros_0/dv_macros.svh:475: `define dv_info(MSG_, VERBOSITY = DUMMY_, ID_ = $sformatf("%m"))
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("VERBOSITY"), 475, 11), nullptr)
      << "VERBOSITY at src/lowrisc_dv_dv_macros_0/dv_macros.svh:475";
  // src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh:8: `define ASSERT_I(__name, __prop)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("__name"), 8, 9), nullptr)
      << "__name at src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh:8";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("__prop"), 8, 9), nullptr)
      << "__prop at src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh:8";
  // src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh:9: `define ASSERT_INIT(__name, __prop)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("__name"), 9, 9), nullptr)
      << "__name at src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh:9";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("__prop"), 9, 9), nullptr)
      << "__prop at src/lowrisc_prim_assert_0.1/rtl/prim_assert_dummy_macros.svh:9";
  // Sampled: 24 more reports of this diagnostic are not checked here.
}

TEST_F(EarlgreyVerilator010521Test, ReportsCompIllegalNetDataType) {
  // src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:9: input bit clk_i,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clk_i"), 9, 21), nullptr)
      << "clk_i at src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:9";
  // src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:10: input bit rst_ni,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("rst_ni"), 10, 21), nullptr)
      << "rst_ni at src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:10";
  // src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:13: input bit dmi_req_ready,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_req_ready"), 13, 21), nullptr)
      << "dmi_req_ready at src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:13";
  // src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:17: input bit dmi_rsp_valid,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_rsp_valid"), 17, 21), nullptr)
      << "dmi_rsp_valid at src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:17";
  // src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:19: input bit [31:0] dmi_rsp_data,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_rsp_data"), 19, 21), nullptr)
      << "dmi_rsp_data at src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:19";
  // Sampled: 1 more report of this diagnostic is not checked here.
}

TEST_F(EarlgreyVerilator010521Test, ReportsUnsupportedTypespec) {
  // src/lowrisc_prim_xilinx_clock_buf_0/rtl/prim_xilinx_clock_buf.sv:10: BUFG bufg_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 10, 3), nullptr)
      << "BUFG at src/lowrisc_prim_xilinx_clock_buf_0/rtl/prim_xilinx_clock_buf.sv:10";
  // src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv:17: BUFGCE u_bufgce (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCE"), 17, 5), nullptr)
      << "BUFGCE at src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv:17";
  // src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:22: BUFGMUX bufgmux_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGMUX"), 22, 5), nullptr)
      << "BUFGMUX at src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:22";
  // src/lowrisc_ip_otp_ctrl_0.1/rtl/otp_ctrl.sv:1083: assert_static_in_generate_invalid
  // assert_static_in_generate_invalid();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("assert_static_in_generate_invalid"), 1083, 7),
            nullptr)
      << "assert_static_in_generate_invalid at src/lowrisc_ip_otp_ctrl_0.1/rtl/otp_ctrl.sv:1083";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
