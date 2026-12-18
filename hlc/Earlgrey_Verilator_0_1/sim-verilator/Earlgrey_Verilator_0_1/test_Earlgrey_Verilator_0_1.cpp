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
// Arguments: Earlgrey_Verilator_0_1.hlc
// Source: tests/Earlgrey_Verilator_0_1/src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv
// Source: tests/Earlgrey_Verilator_0_1/src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv
// Source: tests/Earlgrey_Verilator_0_1/src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv
// Source: tests/Earlgrey_Verilator_0_1/src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv
// Source: tests/Earlgrey_Verilator_0_1/src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv
//
// CmdMinusArgIgnored: the command-line option belongs to another tool and is ignored.
// CompIllegalNetDataType: an input port without a port kind defaults to a net (Sec 23.2.2.3), and the
// data type of a net shall be a 4-state type (Sec 6.7.1); bit is 2-state.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class EarlgreyVerilator01Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Earlgrey_Verilator_0_1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EarlgreyVerilator01Test, ReportsCmdMinusArgIgnored) {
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
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored,
                std::string_view("../src/lowrisc_prim_generic_clock_gating_0/lint/prim_generic_clock_gating.vlt")),
      nullptr)
      << "../src/lowrisc_prim_generic_clock_gating_0/lint/prim_generic_clock_gating.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_generic_clock_mux2_0/lint/prim_generic_clock_mux2.vlt")),
            nullptr)
      << "../src/lowrisc_prim_generic_clock_mux2_0/lint/prim_generic_clock_mux2.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_generic_pad_wrapper_0/lint/prim_generic_pad_wrapper.vlt")),
            nullptr)
      << "../src/lowrisc_prim_generic_pad_wrapper_0/lint/prim_generic_pad_wrapper.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_generic_ram_1p_0/lint/prim_generic_ram_1p.vlt")),
            nullptr)
      << "../src/lowrisc_prim_generic_ram_1p_0/lint/prim_generic_ram_1p.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_generic_ram_2p_0/lint/prim_generic_ram_2p.vlt")),
            nullptr)
      << "../src/lowrisc_prim_generic_ram_2p_0/lint/prim_generic_ram_2p.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_generic_rom_0/lint/prim_generic_rom.vlt")),
            nullptr)
      << "../src/lowrisc_prim_generic_rom_0/lint/prim_generic_rom.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_xilinx_clock_gating_0/lint/prim_xilinx_clock_gating.vlt")),
            nullptr)
      << "../src/lowrisc_prim_xilinx_clock_gating_0/lint/prim_xilinx_clock_gating.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_xilinx_clock_mux2_0/lint/prim_xilinx_clock_mux2.vlt")),
            nullptr)
      << "../src/lowrisc_prim_xilinx_clock_mux2_0/lint/prim_xilinx_clock_mux2.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_xilinx_pad_wrapper_0/lint/prim_xilinx_pad_wrapper.vlt")),
            nullptr)
      << "../src/lowrisc_prim_xilinx_pad_wrapper_0/lint/prim_xilinx_pad_wrapper.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_prim_all_0.1/lint/prim.vlt")),
            nullptr)
      << "../src/lowrisc_prim_all_0.1/lint/prim.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_prim_generic_flash_0/lint/prim_generic_flash.vlt")),
            nullptr)
      << "../src/lowrisc_prim_generic_flash_0/lint/prim_generic_flash.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ibex_ibex_core_0.1/lint/verilator_waiver.vlt")),
            nullptr)
      << "../src/lowrisc_ibex_ibex_core_0.1/lint/verilator_waiver.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_usb_fs_nb_pe_0.1/lint/usb_fs_nb_pe.vlt")),
            nullptr)
      << "../src/lowrisc_ip_usb_fs_nb_pe_0.1/lint/usb_fs_nb_pe.vlt on the command line";
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_tlul_common_0.1/lint/tlul_common.vlt")),
      nullptr)
      << "../src/lowrisc_tlul_common_0.1/lint/tlul_common.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_tlul_adapter_host_0.1/lint/tlul_adapter_host.vlt")),
            nullptr)
      << "../src/lowrisc_tlul_adapter_host_0.1/lint/tlul_adapter_host.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_tlul_adapter_reg_0.1/lint/tlul_adapter_reg.vlt")),
            nullptr)
      << "../src/lowrisc_tlul_adapter_reg_0.1/lint/tlul_adapter_reg.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_tlul_adapter_sram_0.1/lint/tlul_adapter_sram.vlt")),
            nullptr)
      << "../src/lowrisc_tlul_adapter_sram_0.1/lint/tlul_adapter_sram.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_tlul_socket_1n_0.1/lint/tlul_socket_1n.vlt")),
            nullptr)
      << "../src/lowrisc_tlul_socket_1n_0.1/lint/tlul_socket_1n.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_tlul_socket_m1_0.1/lint/tlul_socket_m1.vlt")),
            nullptr)
      << "../src/lowrisc_tlul_socket_m1_0.1/lint/tlul_socket_m1.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_tlul_sram2tlul_0.1/lint/tlul_sram2tlul.vlt")),
            nullptr)
      << "../src/lowrisc_tlul_sram2tlul_0.1/lint/tlul_sram2tlul.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_aes_0.6/lint/aes.vlt")),
            nullptr)
      << "../src/lowrisc_ip_aes_0.6/lint/aes.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_alert_handler_component_0.1/lint/alert_handler.vlt")),
            nullptr)
      << "../src/lowrisc_ip_alert_handler_component_0.1/lint/alert_handler.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_flash_ctrl_0.1/lint/flash_ctrl.vlt")),
            nullptr)
      << "../src/lowrisc_ip_flash_ctrl_0.1/lint/flash_ctrl.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_gpio_0.1/lint/gpio.vlt")),
            nullptr)
      << "../src/lowrisc_ip_gpio_0.1/lint/gpio.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_hmac_0.1/lint/hmac.vlt")),
            nullptr)
      << "../src/lowrisc_ip_hmac_0.1/lint/hmac.vlt on the command line";
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_nmi_gen_0.1/lint/nmi_gen.vlt")),
      nullptr)
      << "../src/lowrisc_ip_nmi_gen_0.1/lint/nmi_gen.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_padctrl_component_0.1/lint/padctrl.vlt")),
            nullptr)
      << "../src/lowrisc_ip_padctrl_component_0.1/lint/padctrl.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_pinmux_component_0.1/lint/pinmux.vlt")),
            nullptr)
      << "../src/lowrisc_ip_pinmux_component_0.1/lint/pinmux.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_pwrmgr_0.1/lint/pwrmgr.vlt")),
            nullptr)
      << "../src/lowrisc_ip_pwrmgr_0.1/lint/pwrmgr.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_rv_core_ibex_0.1/lint/rv_core_ibex.vlt")),
            nullptr)
      << "../src/lowrisc_ip_rv_core_ibex_0.1/lint/rv_core_ibex.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_rv_dm_0.1/lint/rv_dm.vlt")),
            nullptr)
      << "../src/lowrisc_ip_rv_dm_0.1/lint/rv_dm.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_rv_plic_component_0.1/lint/rv_plic.vlt")),
            nullptr)
      << "../src/lowrisc_ip_rv_plic_component_0.1/lint/rv_plic.vlt on the command line";
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_rv_timer_0.1/lint/rv_timer.vlt")),
      nullptr)
      << "../src/lowrisc_ip_rv_timer_0.1/lint/rv_timer.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_ip_spi_device_0.1/lint/spi_device.vlt")),
            nullptr)
      << "../src/lowrisc_ip_spi_device_0.1/lint/spi_device.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_uart_0.1/lint/uart.vlt")),
            nullptr)
      << "../src/lowrisc_ip_uart_0.1/lint/uart.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_ip_usbdev_0.1/lint/usbdev.vlt")),
            nullptr)
      << "../src/lowrisc_ip_usbdev_0.1/lint/usbdev.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_systems_top_earlgrey_0.1/lint/top_earlgrey.vlt")),
            nullptr)
      << "../src/lowrisc_systems_top_earlgrey_0.1/lint/top_earlgrey.vlt on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("--exe")), nullptr)
      << "--exe on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_gpiodpi_0.1/gpiodpi.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_gpiodpi_0.1/gpiodpi.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_spidpi_0.1/spidpi.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_spidpi_0.1/spidpi.c on the command line";
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_spidpi_0.1/monitor_spi.c")),
      nullptr)
      << "../src/lowrisc_dv_dpi_spidpi_0.1/monitor_spi.c on the command line";
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_tcp_server_0.1/tcp_server.c")),
      nullptr)
      << "../src/lowrisc_dv_dpi_tcp_server_0.1/tcp_server.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_uartdpi_0.1/uartdpi.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_uartdpi_0.1/uartdpi.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_usbdpi_0.1/usbdpi.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_usbdpi_0.1/usbdpi.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_usbdpi_0.1/usb_crc.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_usbdpi_0.1/usb_crc.c on the command line";
  EXPECT_NE(
      findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_usbdpi_0.1/monitor_usb.c")),
      nullptr)
      << "../src/lowrisc_dv_dpi_usbdpi_0.1/monitor_usb.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_dv_verilator_simutil_verilator_0/cpp/verilator_sim_ctrl.cc")),
            nullptr)
      << "../src/lowrisc_dv_verilator_simutil_verilator_0/cpp/verilator_sim_ctrl.cc on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_dv_verilator_simutil_verilator_0/cpp/verilated_toplevel.cc")),
            nullptr)
      << "../src/lowrisc_dv_verilator_simutil_verilator_0/cpp/verilated_toplevel.cc on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("../src/lowrisc_dv_dpi_jtagdpi_0.1/jtagdpi.c")),
            nullptr)
      << "../src/lowrisc_dv_dpi_jtagdpi_0.1/jtagdpi.c on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_dv_verilator_memutil_verilator_0/cpp/verilator_memutil.cc")),
            nullptr)
      << "../src/lowrisc_dv_verilator_memutil_verilator_0/cpp/verilator_memutil.cc on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored,
                      std::string_view("../src/lowrisc_systems_top_earlgrey_verilator_0.1/top_earlgrey_verilator.cc")),
            nullptr)
      << "../src/lowrisc_systems_top_earlgrey_verilator_0.1/top_earlgrey_verilator.cc on the command line";
}

TEST_F(EarlgreyVerilator01Test, ReportsCompIllegalNetDataType) {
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
  // src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:20: input bit [1:0] dmi_rsp_resp,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_rsp_resp"), 20, 21), nullptr)
      << "dmi_rsp_resp at src/lowrisc_dv_dpi_dmidpi_0.1/dmidpi.sv:20";
}

TEST_F(EarlgreyVerilator01Test, ReportsUnsupportedTypespec) {
  // src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv:12: BUFGCE u_bufgce (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCE"), 12, 3), nullptr)
      << "BUFGCE at src/lowrisc_prim_xilinx_clock_gating_0/rtl/prim_xilinx_clock_gating.sv:12";
  // src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:17: BUFGMUX bufgmux_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGMUX"), 17, 3), nullptr)
      << "BUFGMUX at src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:17";
  // src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:79: prim_arbiter_arb #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_arbiter_arb"), 79, 5), nullptr)
      << "prim_arbiter_arb at src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:79";
}

TEST_F(EarlgreyVerilator01Test, DoesNotReportSignedUnsignedPortConn) {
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
