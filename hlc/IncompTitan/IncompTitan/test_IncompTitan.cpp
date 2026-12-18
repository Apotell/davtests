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
// Source: tests/IncompTitan/src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv
// Source: tests/IncompTitan/src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv
// Source: tests/IncompTitan/src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv
// Source: tests/IncompTitan/src/lowrisc_prim_abstract_flop_0/prim_flop.sv
// Source: tests/IncompTitan/src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv
// Source: tests/IncompTitan/src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv
// Source: tests/IncompTitan/src/lowrisc_prim_ram_1p_adv_0.1/rtl/prim_ram_1p_adv.sv
// Source: tests/IncompTitan/src/lowrisc_tlul_common_0.1/rtl/tlul_fifo_sync.sv
// Source: tests/IncompTitan/src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv
// Source: tests/IncompTitan/src/lowrisc_tlul_socket_1n_0.1/rtl/tlul_socket_1n.sv
// Source: tests/IncompTitan/src/lowrisc_tlul_socket_m1_0.1/rtl/tlul_socket_m1.sv
// Source: tests/IncompTitan/src/lowrisc_ip_aes_0.6/rtl/aes_core.sv
// Source: tests/IncompTitan/src/lowrisc_ip_aes_0.6/rtl/aes.sv
// Source: tests/IncompTitan/src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv
// Source: tests/IncompTitan/src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv
// Source: tests/IncompTitan/src/lowrisc_ip_flash_ctrl_0.1/rtl/flash_mp.sv
// Source: tests/IncompTitan/src/lowrisc_ip_gpio_0.1/rtl/gpio.sv
// Source: tests/IncompTitan/src/lowrisc_ip_hmac_0.1/rtl/sha2.sv
// Source: tests/IncompTitan/src/lowrisc_ip_hmac_0.1/rtl/hmac.sv
// Source: tests/IncompTitan/src/lowrisc_ip_otbn_0.1/rtl/otbn.sv
// Source: tests/IncompTitan/src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv
// Source: tests/IncompTitan/src/lowrisc_ip_pinmux_component_0.1/rtl/pinmux_wkup.sv
// Source: tests/IncompTitan/src/lowrisc_ip_rv_timer_0.1/rtl/rv_timer.sv
// Source: tests/IncompTitan/src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv
// Source: tests/IncompTitan/src/lowrisc_ip_uart_0.1/rtl/uart.sv
// Source: tests/IncompTitan/src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv
// Source: tests/IncompTitan/src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv
// Source: tests/IncompTitan/src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr_cdc.sv
// Source: tests/IncompTitan/src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv
// Source: tests/IncompTitan/src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv
// Source: tests/IncompTitan/src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv
// Source: tests/IncompTitan/src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv
// Source: tests/IncompTitan/src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv
// Source: tests/IncompTitan/src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_if_stage.sv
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
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:20: parameter
  // otp_ctrl_pkg::lfsr_seed_t RndCnstOtpCtrlLfsrSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::lfsr_seed_t"), 20, 13), nullptr)
      << "otp_ctrl_pkg::lfsr_seed_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:20";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:25: parameter
  // otp_ctrl_pkg::lfsr_perm_t RndCnstOtpCtrlLfsrPerm = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::lfsr_perm_t"), 25, 13), nullptr)
      << "otp_ctrl_pkg::lfsr_perm_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:25";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:30: parameter
  // otp_ctrl_pkg::key_array_t RndCnstOtpCtrlKey = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::key_array_t"), 30, 13), nullptr)
      << "otp_ctrl_pkg::key_array_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:30";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:36: parameter
  // otp_ctrl_pkg::digest_const_array_t RndCnstOtpCtrlDigestConst = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::digest_const_array_t"), 36, 13),
            nullptr)
      << "otp_ctrl_pkg::digest_const_array_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:36";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:43: parameter
  // otp_ctrl_pkg::digest_iv_array_t RndCnstOtpCtrlDigestIV = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::digest_iv_array_t"), 43, 13),
            nullptr)
      << "otp_ctrl_pkg::digest_iv_array_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:43";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:49: parameter lc_ctrl_pkg::lc_token_t
  // RndCnstOtpCtrlRawUnlockToken = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 49, 13), nullptr)
      << "lc_ctrl_pkg::lc_token_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:49";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:57: parameter
  // lc_ctrl_pkg::lc_keymgr_div_t RndCnstLcCtrlLcKeymgrDivInvalid = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_keymgr_div_t"), 57, 13),
            nullptr)
      << "lc_ctrl_pkg::lc_keymgr_div_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:57";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:62: parameter
  // lc_ctrl_pkg::lc_keymgr_div_t RndCnstLcCtrlLcKeymgrDivTestDevRma = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_keymgr_div_t"), 62, 13),
            nullptr)
      << "lc_ctrl_pkg::lc_keymgr_div_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:62";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:67: parameter
  // lc_ctrl_pkg::lc_keymgr_div_t RndCnstLcCtrlLcKeymgrDivProduction = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_keymgr_div_t"), 67, 13),
            nullptr)
      << "lc_ctrl_pkg::lc_keymgr_div_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:67";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:88: parameter
  // otp_ctrl_pkg::sram_key_t RndCnstSramCtrlRetSramKey = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::sram_key_t"), 88, 13), nullptr)
      << "otp_ctrl_pkg::sram_key_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:88";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:93: parameter
  // otp_ctrl_pkg::sram_nonce_t RndCnstSramCtrlRetSramNonce = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::sram_nonce_t"), 93, 13), nullptr)
      << "otp_ctrl_pkg::sram_nonce_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:93";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:124: parameter
  // keymgr_pkg::lfsr_seed_t RndCnstKeymgrLfsrSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::lfsr_seed_t"), 124, 13), nullptr)
      << "keymgr_pkg::lfsr_seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:124";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:129: parameter
  // keymgr_pkg::lfsr_perm_t RndCnstKeymgrLfsrPerm = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::lfsr_perm_t"), 129, 13), nullptr)
      << "keymgr_pkg::lfsr_perm_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:129";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:135: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrRevisionSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 135, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:135";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:140: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrCreatorIdentitySeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 140, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:140";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:145: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrOwnerIntIdentitySeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 145, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:145";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:150: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrOwnerIdentitySeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 150, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:150";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:155: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrSoftOutputSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 155, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:155";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:160: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrHardOutputSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 160, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:160";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:165: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrAesSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 165, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:165";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:170: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrHmacSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 170, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:170";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:175: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrKmacSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 175, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:175";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:180: parameter keymgr_pkg::seed_t
  // RndCnstKeymgrNoneSeed = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::seed_t"), 180, 13), nullptr)
      << "keymgr_pkg::seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:180";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:188: parameter
  // otp_ctrl_pkg::sram_key_t RndCnstSramCtrlMainSramKey = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::sram_key_t"), 188, 13), nullptr)
      << "otp_ctrl_pkg::sram_key_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:188";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:193: parameter
  // otp_ctrl_pkg::sram_nonce_t RndCnstSramCtrlMainSramNonce = {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::sram_nonce_t"), 193, 13), nullptr)
      << "otp_ctrl_pkg::sram_nonce_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey_rnd_cnst_pkg.sv:193";
  // src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:22: BUFGMUX bufgmux_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGMUX"), 22, 5), nullptr)
      << "BUFGMUX at src/lowrisc_prim_xilinx_clock_mux2_0/rtl/prim_xilinx_clock_mux2.sv:22";
  // src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv:70: IOBUF i_iobuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IOBUF"), 70, 5), nullptr)
      << "IOBUF at src/lowrisc_prim_xilinx_pad_wrapper_0/rtl/prim_xilinx_pad_wrapper.sv:70";
  // src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:276: prim_secded_28_22_enc tag_ecc_enc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_28_22_enc"), 276, 5), nullptr)
      << "prim_secded_28_22_enc at src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:276";
  // src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:284: prim_secded_72_64_enc data_ecc_enc (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_72_64_enc"), 284, 5), nullptr)
      << "prim_secded_72_64_enc at src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:284";
  // src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:406: prim_secded_28_22_dec data_ecc_dec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_28_22_dec"), 406, 7), nullptr)
      << "prim_secded_28_22_dec at src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:406";
  // src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:417: prim_secded_72_64_dec data_ecc_dec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_72_64_dec"), 417, 5), nullptr)
      << "prim_secded_72_64_dec at src/lowrisc_ibex_ibex_icache_0.1/rtl/ibex_icache.sv:417";
  // src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:104: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 104, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:104";
  // src/lowrisc_tlul_common_0.1/rtl/tlul_fifo_sync.sv:32: prim_fifo_sync #(.Width(REQFIFO_WIDTH), .Pass(ReqPass),
  // .Depth(ReqDepth)) reqfifo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 32, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_tlul_common_0.1/rtl/tlul_fifo_sync.sv:32";
  // src/lowrisc_tlul_common_0.1/rtl/tlul_fifo_sync.sv:64: prim_fifo_sync #(.Width(RSPFIFO_WIDTH), .Pass(RspPass),
  // .Depth(RspDepth)) rspfifo (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 64, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_tlul_common_0.1/rtl/tlul_fifo_sync.sv:64";
  // src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv:286: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 286, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv:286";
  // src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv:307: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 307, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv:307";
  // src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv:330: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 330, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_tlul_adapter_sram_0.1/rtl/tlul_adapter_sram.sv:330";
  // src/lowrisc_tlul_socket_1n_0.1/rtl/tlul_socket_1n.sv:213: tlul_err_resp err_resp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("tlul_err_resp"), 213, 3), nullptr)
      << "tlul_err_resp at src/lowrisc_tlul_socket_1n_0.1/rtl/tlul_socket_1n.sv:213";
  // src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:134: aes_prng_clearing #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("aes_prng_clearing"), 134, 3), nullptr)
      << "aes_prng_clearing at src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:134";
  // src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:259: aes_ctr u_aes_ctr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("aes_ctr"), 259, 3), nullptr)
      << "aes_ctr at src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:259";
  // src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:325: aes_cipher_core #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("aes_cipher_core"), 325, 3), nullptr)
      << "aes_cipher_core at src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:325";
  // src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:435: prim_subreg_shadow #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_subreg_shadow"), 435, 3), nullptr)
      << "prim_subreg_shadow at src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:435";
  // src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:474: aes_control #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("aes_control"), 474, 3), nullptr)
      << "aes_control at src/lowrisc_ip_aes_0.6/rtl/aes_core.sv:474";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:80: alert_handler_ping_timer #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("alert_handler_ping_timer"), 80, 3), nullptr)
      << "alert_handler_ping_timer at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:80";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:132: alert_handler_class i_class (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("alert_handler_class"), 132, 3), nullptr)
      << "alert_handler_class at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:132";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:163: alert_handler_esc_timer i_esc_timer (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("alert_handler_esc_timer"), 163, 5), nullptr)
      << "alert_handler_esc_timer at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:163";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:198: prim_esc_sender i_esc_sender (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_esc_sender"), 198, 5), nullptr)
      << "prim_esc_sender at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:198";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:45: output otp_ctrl_pkg::flash_otp_key_req_t otp_o,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::flash_otp_key_req_t"), 45, 16),
            nullptr)
      << "otp_ctrl_pkg::flash_otp_key_req_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:45";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:49: output lc_ctrl_pkg::lc_tx_t rma_ack_o,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 49, 16), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:49";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:194: lc_ctrl_pkg::lc_tx_t lc_creator_seed_sw_rw_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 194, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:194";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:195: lc_ctrl_pkg::lc_tx_t lc_owner_seed_sw_rw_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 195, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:195";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:196: lc_ctrl_pkg::lc_tx_t lc_iso_part_sw_rd_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 196, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:196";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:197: lc_ctrl_pkg::lc_tx_t lc_iso_part_sw_wr_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 197, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:197";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:198: lc_ctrl_pkg::lc_tx_t lc_seed_hw_rd_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 198, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:198";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:30: input lc_ctrl_pkg::lc_tx_t
  // lc_creator_seed_sw_rw_en_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 30, 9), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:30";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:31: input lc_ctrl_pkg::lc_tx_t
  // lc_owner_seed_sw_rw_en_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 31, 9), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:31";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:32: input lc_ctrl_pkg::lc_tx_t lc_iso_part_sw_rd_en_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 32, 9), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:32";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:33: input lc_ctrl_pkg::lc_tx_t lc_iso_part_sw_wr_en_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 33, 9), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:33";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:34: input lc_ctrl_pkg::lc_tx_t lc_seed_hw_rd_en_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 34, 9), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:34";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:46: input otp_ctrl_pkg::flash_otp_key_rsp_t otp_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::flash_otp_key_rsp_t"), 46, 16),
            nullptr)
      << "otp_ctrl_pkg::flash_otp_key_rsp_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:46";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:47: input lc_ctrl_pkg::lc_tx_t rma_req_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 47, 16), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:47";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:48: input lc_ctrl_pkg::lc_flash_rma_seed_t rma_seed_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_flash_rma_seed_t"), 48, 16),
            nullptr)
      << "lc_ctrl_pkg::lc_flash_rma_seed_t at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:48";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:201: prim_lc_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_lc_sync"), 201, 3), nullptr)
      << "prim_lc_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:201";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:210: prim_lc_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_lc_sync"), 210, 3), nullptr)
      << "prim_lc_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:210";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:219: prim_lc_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_lc_sync"), 219, 3), nullptr)
      << "prim_lc_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:219";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:228: prim_lc_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_lc_sync"), 228, 3), nullptr)
      << "prim_lc_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:228";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:237: prim_lc_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_lc_sync"), 237, 3), nullptr)
      << "prim_lc_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:237";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:264: flash_ctrl_arb u_ctrl_arb (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_ctrl_arb"), 264, 3), nullptr)
      << "flash_ctrl_arb at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:264";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:356: flash_ctrl_lcmgr #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_ctrl_lcmgr"), 356, 3), nullptr)
      << "flash_ctrl_lcmgr at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:356";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:443: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 443, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:443";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:465: flash_ctrl_prog u_flash_ctrl_prog (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_ctrl_prog"), 465, 3), nullptr)
      << "flash_ctrl_prog at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:465";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:524: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 524, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:524";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:541: flash_ctrl_rd u_flash_ctrl_rd (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_ctrl_rd"), 541, 3), nullptr)
      << "flash_ctrl_rd at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:541";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:567: flash_ctrl_erase u_flash_ctrl_erase (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_ctrl_erase"), 567, 3), nullptr)
      << "flash_ctrl_erase at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:567";
  // src/lowrisc_ip_flash_ctrl_0.1/rtl/flash_mp.sv:143: flash_mp_data_region_sel #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_mp_data_region_sel"), 143, 3), nullptr)
      << "flash_mp_data_region_sel at src/lowrisc_ip_flash_ctrl_0.1/rtl/flash_mp.sv:143";
  // src/lowrisc_ip_flash_ctrl_0.1/rtl/flash_mp.sv:153: flash_mp_data_region_sel #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_mp_data_region_sel"), 153, 3), nullptr)
      << "flash_mp_data_region_sel at src/lowrisc_ip_flash_ctrl_0.1/rtl/flash_mp.sv:153";
  // src/lowrisc_ip_hmac_0.1/rtl/sha2.sv:290: sha2_pad u_pad (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sha2_pad"), 290, 3), nullptr)
      << "sha2_pad at src/lowrisc_ip_hmac_0.1/rtl/sha2.sv:290";
  // src/lowrisc_ip_hmac_0.1/rtl/hmac.sv:263: prim_fifo_sync #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_fifo_sync"), 263, 3), nullptr)
      << "prim_fifo_sync at src/lowrisc_ip_hmac_0.1/rtl/hmac.sv:263";
  // src/lowrisc_ip_hmac_0.1/rtl/hmac.sv:346: prim_packer #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_packer"), 346, 3), nullptr)
      << "prim_packer at src/lowrisc_ip_hmac_0.1/rtl/hmac.sv:346";
  // src/lowrisc_ip_hmac_0.1/rtl/hmac.sv:368: hmac_core u_hmac (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("hmac_core"), 368, 3), nullptr)
      << "hmac_core at src/lowrisc_ip_hmac_0.1/rtl/hmac.sv:368";
  // src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:345: otbn_reg_top u_reg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otbn_reg_top"), 345, 3), nullptr)
      << "otbn_reg_top at src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:345";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:62: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 62, 3), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:62";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:75: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 75, 3), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:75";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:88: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 88, 3), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:88";
  // src/lowrisc_ip_pinmux_component_0.1/rtl/pinmux_wkup.sv:164: prim_pulse_sync i_prim_pulse_sync_cause (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 164, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_pinmux_component_0.1/rtl/pinmux_wkup.sv:164";
  // src/lowrisc_ip_rv_timer_0.1/rtl/rv_timer.sv:94: timer_core #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("timer_core"), 94, 5), nullptr)
      << "timer_core at src/lowrisc_ip_rv_timer_0.1/rtl/rv_timer.sv:94";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:261: prim_pulse_sync u_rxf_overflow (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 261, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:261";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:273: prim_pulse_sync u_txf_underflow (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 273, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:273";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:321: prim_clock_buf u_clk_spi_in_buf(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_clock_buf"), 321, 3), nullptr)
      << "prim_clock_buf at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:321";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:325: prim_clock_buf u_clk_spi_out_buf(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_clock_buf"), 325, 3), nullptr)
      << "prim_clock_buf at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:325";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:339: spi_fwmode u_fwmode (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("spi_fwmode"), 339, 3), nullptr)
      << "spi_fwmode at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:339";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:416: spi_fwm_rxf_ctrl #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("spi_fwm_rxf_ctrl"), 416, 3), nullptr)
      << "spi_fwm_rxf_ctrl at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:416";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:447: spi_fwm_txf_ctrl #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("spi_fwm_txf_ctrl"), 447, 3), nullptr)
      << "spi_fwm_txf_ctrl at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:447";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:530: prim_ram_2p_adv #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_ram_2p_adv"), 530, 3), nullptr)
      << "prim_ram_2p_adv at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:530";
  // src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:565: spi_device_reg_top u_reg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("spi_device_reg_top"), 565, 3), nullptr)
      << "spi_device_reg_top at src/lowrisc_ip_spi_device_0.1/rtl/spi_device.sv:565";
  // src/lowrisc_ip_uart_0.1/rtl/uart.sv:49: uart_core uart_core (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uart_core"), 49, 3), nullptr)
      << "uart_core at src/lowrisc_ip_uart_0.1/rtl/uart.sv:49";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:315: prim_pulse_sync usbdev_data_toggle_clear (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 315, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:315";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:336: prim_pulse_sync usbdev_setsent (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 336, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:336";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:361: prim_pulse_sync usbdev_sync_in_err (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 361, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:361";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:370: prim_pulse_sync usbdev_sync_out_err (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 370, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:370";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:379: prim_pulse_sync usbdev_outrdyclr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 379, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:379";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:388: prim_pulse_sync sync_usb_event_rx_crc_err (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 388, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:388";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:397: prim_pulse_sync sync_usb_event_rx_pid_err (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 397, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:397";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:406: prim_pulse_sync sync_usb_event_rx_bitstuff_err (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 406, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:406";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:415: prim_pulse_sync sync_usb_event_frame (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 415, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:415";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:477: usbdev_usbif #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("usbdev_usbif"), 477, 3), nullptr)
      << "usbdev_usbif at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:477";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:585: usbdev_flop_2syncpulse #(.Width(5)) syncevent (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("usbdev_flop_2syncpulse"), 585, 3), nullptr)
      << "usbdev_flop_2syncpulse at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:585";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:595: prim_pulse_sync usbdev_resume (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 595, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:595";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:607: prim_pulse_sync usbdev_devclr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 607, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:607";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:618: prim_pulse_sync sync_usb_event_av_empty (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 618, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:618";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:628: prim_pulse_sync sync_usb_event_rx_full (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 628, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:628";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:675: prim_ram_2p_async_adv #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_ram_2p_async_adv"), 675, 3), nullptr)
      << "prim_ram_2p_async_adv at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:675";
  // src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:67: prim_esc_receiver u_esc_rx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_esc_receiver"), 67, 3), nullptr)
      << "prim_esc_receiver at src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:67";
  // src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:271: pwrmgr_slow_fsm i_slow_fsm (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pwrmgr_slow_fsm"), 271, 3), nullptr)
      << "pwrmgr_slow_fsm at src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:271";
  // src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:302: pwrmgr_fsm i_fsm (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pwrmgr_fsm"), 302, 3), nullptr)
      << "pwrmgr_fsm at src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:302";
  // src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:365: pwrmgr_wake_info i_wake_info (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pwrmgr_wake_info"), 365, 3), nullptr)
      << "pwrmgr_wake_info at src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr.sv:365";
  // src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr_cdc.sv:92: prim_pulse_sync i_slow_cdc_sync (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 92, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr_cdc.sv:92";
  // src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr_cdc.sv:202: prim_pulse_sync i_scdc_sync (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pulse_sync"), 202, 3), nullptr)
      << "prim_pulse_sync at src/lowrisc_ip_pwrmgr_0.1/rtl/pwrmgr_cdc.sv:202";
  // src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:241: rv_plic_gateway #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rv_plic_gateway"), 241, 3), nullptr)
      << "rv_plic_gateway at src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:241";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:65: output ast_wrapper_pkg::ast_alert_rsp_t
  // sensor_ctrl_ast_alert_rsp_o,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ast_wrapper_pkg::ast_alert_rsp_t"), 65, 10),
            nullptr)
      << "ast_wrapper_pkg::ast_alert_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:65";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:71: output otp_ctrl_pkg::otp_ast_req_t
  // otp_ctrl_otp_ast_pwr_seq_o,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::otp_ast_req_t"), 71, 10), nullptr)
      << "otp_ctrl_pkg::otp_ast_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:71";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:261: entropy_src_pkg::entropy_src_hw_if_req_t
  // csrng_entropy_src_hw_if_req;
  EXPECT_NE(
      findEvent(EventType::UnsupportedTypespec, std::string_view("entropy_src_pkg::entropy_src_hw_if_req_t"), 261, 3),
      nullptr)
      << "entropy_src_pkg::entropy_src_hw_if_req_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:261";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:262: entropy_src_pkg::entropy_src_hw_if_rsp_t
  // csrng_entropy_src_hw_if_rsp;
  EXPECT_NE(
      findEvent(EventType::UnsupportedTypespec, std::string_view("entropy_src_pkg::entropy_src_hw_if_rsp_t"), 262, 3),
      nullptr)
      << "entropy_src_pkg::entropy_src_hw_if_rsp_t at "
         "src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:262";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:266: otp_ctrl_pkg::flash_otp_key_req_t
  // flash_ctrl_otp_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::flash_otp_key_req_t"), 266, 3),
            nullptr)
      << "otp_ctrl_pkg::flash_otp_key_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:266";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:267: otp_ctrl_pkg::flash_otp_key_rsp_t
  // flash_ctrl_otp_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::flash_otp_key_rsp_t"), 267, 3),
            nullptr)
      << "otp_ctrl_pkg::flash_otp_key_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:267";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:268: lc_ctrl_pkg::lc_tx_t flash_ctrl_rma_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 268, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:268";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:269: lc_ctrl_pkg::lc_tx_t flash_ctrl_rma_ack;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 269, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:269";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:270: lc_ctrl_pkg::lc_flash_rma_seed_t
  // flash_ctrl_rma_seed;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_flash_rma_seed_t"), 270, 3),
            nullptr)
      << "lc_ctrl_pkg::lc_flash_rma_seed_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:270";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:271: sram_ctrl_pkg::sram_scr_req_t
  // sram_ctrl_main_sram_scr_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram_ctrl_pkg::sram_scr_req_t"), 271, 3),
            nullptr)
      << "sram_ctrl_pkg::sram_scr_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:271";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:272: sram_ctrl_pkg::sram_scr_rsp_t
  // sram_ctrl_main_sram_scr_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram_ctrl_pkg::sram_scr_rsp_t"), 272, 3),
            nullptr)
      << "sram_ctrl_pkg::sram_scr_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:272";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:273: sram_ctrl_pkg::sram_scr_req_t
  // sram_ctrl_ret_sram_scr_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram_ctrl_pkg::sram_scr_req_t"), 273, 3),
            nullptr)
      << "sram_ctrl_pkg::sram_scr_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:273";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:274: sram_ctrl_pkg::sram_scr_rsp_t
  // sram_ctrl_ret_sram_scr_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram_ctrl_pkg::sram_scr_rsp_t"), 274, 3),
            nullptr)
      << "sram_ctrl_pkg::sram_scr_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:274";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:288: otp_ctrl_pkg::otp_keymgr_key_t
  // otp_ctrl_otp_keymgr_key;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::otp_keymgr_key_t"), 288, 3),
            nullptr)
      << "otp_ctrl_pkg::otp_keymgr_key_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:288";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:289: keymgr_pkg::hw_key_req_t keymgr_kmac_key;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::hw_key_req_t"), 289, 3), nullptr)
      << "keymgr_pkg::hw_key_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:289";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:290: keymgr_pkg::kmac_data_req_t
  // keymgr_kmac_data_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::kmac_data_req_t"), 290, 3), nullptr)
      << "keymgr_pkg::kmac_data_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:290";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:291: keymgr_pkg::kmac_data_rsp_t
  // keymgr_kmac_data_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr_pkg::kmac_data_rsp_t"), 291, 3), nullptr)
      << "keymgr_pkg::kmac_data_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:291";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:293: otp_ctrl_pkg::otp_lc_data_t
  // otp_ctrl_otp_lc_data;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::otp_lc_data_t"), 293, 3), nullptr)
      << "otp_ctrl_pkg::otp_lc_data_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:293";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:294: otp_ctrl_pkg::lc_otp_program_req_t
  // lc_ctrl_lc_otp_program_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::lc_otp_program_req_t"), 294, 3),
            nullptr)
      << "otp_ctrl_pkg::lc_otp_program_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:294";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:295: otp_ctrl_pkg::lc_otp_program_rsp_t
  // lc_ctrl_lc_otp_program_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::lc_otp_program_rsp_t"), 295, 3),
            nullptr)
      << "otp_ctrl_pkg::lc_otp_program_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:295";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:296: otp_ctrl_pkg::lc_otp_token_req_t
  // lc_ctrl_lc_otp_token_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::lc_otp_token_req_t"), 296, 3),
            nullptr)
      << "otp_ctrl_pkg::lc_otp_token_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:296";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:297: otp_ctrl_pkg::lc_otp_token_rsp_t
  // lc_ctrl_lc_otp_token_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::lc_otp_token_rsp_t"), 297, 3),
            nullptr)
      << "otp_ctrl_pkg::lc_otp_token_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:297";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:298: otp_ctrl_part_pkg::otp_hw_cfg_t
  // otp_ctrl_otp_hw_cfg;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_part_pkg::otp_hw_cfg_t"), 298, 3),
            nullptr)
      << "otp_ctrl_part_pkg::otp_hw_cfg_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:298";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:299: lc_ctrl_pkg::lc_keymgr_div_t
  // lc_ctrl_lc_keymgr_div;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_keymgr_div_t"), 299, 3),
            nullptr)
      << "lc_ctrl_pkg::lc_keymgr_div_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:299";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:300: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_dft_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 300, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:300";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:301: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_nvm_debug_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 301, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:301";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:302: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_hw_debug_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 302, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:302";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:303: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_cpu_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 303, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:303";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:304: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_escalate_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 304, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:304";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:305: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_check_byp_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 305, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:305";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:306: lc_ctrl_pkg::lc_tx_t lc_ctrl_lc_clk_byp_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 306, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:306";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:307: lc_ctrl_pkg::lc_tx_t
  // lc_ctrl_lc_creator_seed_sw_rw_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 307, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:307";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:308: lc_ctrl_pkg::lc_tx_t
  // lc_ctrl_lc_owner_seed_sw_rw_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 308, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:308";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:309: lc_ctrl_pkg::lc_tx_t
  // lc_ctrl_lc_iso_part_sw_rd_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 309, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:309";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:310: lc_ctrl_pkg::lc_tx_t
  // lc_ctrl_lc_iso_part_sw_wr_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 310, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:310";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:311: lc_ctrl_pkg::lc_tx_t
  // lc_ctrl_lc_seed_hw_rd_en;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 311, 3), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:311";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:481: jtag_pkg::jtag_req_t jtag_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("jtag_pkg::jtag_req_t"), 481, 3), nullptr)
      << "jtag_pkg::jtag_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:481";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:482: jtag_pkg::jtag_rsp_t jtag_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("jtag_pkg::jtag_rsp_t"), 482, 3), nullptr)
      << "jtag_pkg::jtag_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:482";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:64: input ast_wrapper_pkg::ast_alert_req_t
  // sensor_ctrl_ast_alert_req_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ast_wrapper_pkg::ast_alert_req_t"), 64, 10),
            nullptr)
      << "ast_wrapper_pkg::ast_alert_req_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:64";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:66: input ast_wrapper_pkg::ast_status_t
  // sensor_ctrl_ast_status_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ast_wrapper_pkg::ast_status_t"), 66, 10),
            nullptr)
      << "ast_wrapper_pkg::ast_status_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:66";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:72: input otp_ctrl_pkg::otp_ast_rsp_t
  // otp_ctrl_otp_ast_pwr_seq_h_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl_pkg::otp_ast_rsp_t"), 72, 10), nullptr)
      << "otp_ctrl_pkg::otp_ast_rsp_t at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:72";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:425: rv_core_ibex #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rv_core_ibex"), 425, 3), nullptr)
      << "rv_core_ibex at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:425";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:492: rv_dm #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rv_dm"), 492, 3), nullptr)
      << "rv_dm at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:492";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:549: prim_rom_adv #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_rom_adv"), 549, 3), nullptr)
      << "prim_rom_adv at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:549";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:595: prim_ram_1p_scr #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_ram_1p_scr"), 595, 3), nullptr)
      << "prim_ram_1p_scr at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:595";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:654: prim_ram_1p_scr #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_ram_1p_scr"), 654, 3), nullptr)
      << "prim_ram_1p_scr at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:654";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:714: flash_phy u_flash_eflash (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_phy"), 714, 3), nullptr)
      << "flash_phy at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:714";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:824: sensor_ctrl u_sensor_ctrl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sensor_ctrl"), 824, 3), nullptr)
      << "sensor_ctrl at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:824";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:846: otp_ctrl #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otp_ctrl"), 846, 3), nullptr)
      << "otp_ctrl at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:846";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:897: lc_ctrl #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl"), 897, 3), nullptr)
      << "lc_ctrl at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:897";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:973: nmi_gen u_nmi_gen (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("nmi_gen"), 973, 3), nullptr)
      << "nmi_gen at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:973";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1021: rstmgr u_rstmgr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rstmgr"), 1021, 3), nullptr)
      << "rstmgr at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1021";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1046: clkmgr u_clkmgr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clkmgr"), 1046, 3), nullptr)
      << "clkmgr at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1046";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1171: sram_ctrl #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram_ctrl"), 1171, 3), nullptr)
      << "sram_ctrl at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1171";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1288: kmac #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("kmac"), 1288, 3), nullptr)
      << "kmac at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1288";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1311: keymgr #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("keymgr"), 1311, 3), nullptr)
      << "keymgr at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1311";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1355: csrng #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("csrng"), 1355, 3), nullptr)
      << "csrng at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1355";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1378: entropy_src u_entropy_src (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("entropy_src"), 1378, 3), nullptr)
      << "entropy_src at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1378";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1403: edn u_edn0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("edn"), 1403, 3), nullptr)
      << "edn at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1403";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1420: edn u_edn1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("edn"), 1420, 3), nullptr)
      << "edn at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1420";
  // src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1437: sram_ctrl #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sram_ctrl"), 1437, 3), nullptr)
      << "sram_ctrl at src/lowrisc_systems_top_earlgrey_0.1/rtl/autogen/top_earlgrey.sv:1437";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:27: IBUFG io_clk_ibufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUFG"), 27, 3), nullptr)
      << "IBUFG at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:27";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:33: IBUF io_rst_ibuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 33, 3), nullptr)
      << "IBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:33";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:38: PLLE2_ADV #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("PLLE2_ADV"), 38, 3), nullptr)
      << "PLLE2_ADV at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:38";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:81: BUFG clk_fb_bufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 81, 3), nullptr)
      << "BUFG at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:81";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:87: BUFG clk_10_bufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 87, 5), nullptr)
      << "BUFG at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:87";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:92: BUFG clk_48_bufg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 92, 5), nullptr)
      << "BUFG at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/clkgen_xil7series.sv:92";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:363: ast_wrapper_pkg::ast_rst_t
  // ast_base_rst;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ast_wrapper_pkg::ast_rst_t"), 363, 3), nullptr)
      << "ast_wrapper_pkg::ast_rst_t at "
         "src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:363";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:364:
  // ast_wrapper_pkg::ast_alert_req_t ast_base_alerts;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ast_wrapper_pkg::ast_alert_req_t"), 364, 3),
            nullptr)
      << "ast_wrapper_pkg::ast_alert_req_t at "
         "src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:364";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:365: ast_wrapper_pkg::ast_status_t
  // ast_base_status;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ast_wrapper_pkg::ast_status_t"), 365, 3),
            nullptr)
      << "ast_wrapper_pkg::ast_status_t at "
         "src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:365";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:238: OBUF o_uphy_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUF"), 238, 3), nullptr)
      << "OBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:238";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:242: OBUF o_uphy_dn (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUF"), 242, 3), nullptr)
      << "OBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:242";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:246: OBUF o_uphy_pu (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUF"), 246, 3), nullptr)
      << "OBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:246";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:250: OBUF o_uphy_oe_N (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("OBUF"), 250, 3), nullptr)
      << "OBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:250";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:258: IBUF i_uphy_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 258, 3), nullptr)
      << "IBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:258";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:262: IBUF i_uphy_dn (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 262, 3), nullptr)
      << "IBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:262";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:266: IBUF i_uphy_d (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 266, 3), nullptr)
      << "IBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:266";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:270: IBUF i_uphy_sense (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("IBUF"), 270, 3), nullptr)
      << "IBUF at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:270";
  // src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:339: BUFG jtag_buf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFG"), 339, 3), nullptr)
      << "BUFG at src/lowrisc_systems_top_earlgrey_nexysvideo_0.1/rtl/top_earlgrey_nexysvideo.sv:339";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_if_stage.sv:455: ibex_branch_predict branch_predict_i (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ibex_branch_predict"), 455, 5), nullptr)
      << "ibex_branch_predict at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_if_stage.sv:455";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "prim_xilinx_flop is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_prim_abstract_flop_0/prim_flop.sv:33: prim_xilinx_flop #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_xilinx_flop"), 33, 5), nullptr)
      << "prim_xilinx_flop at src/lowrisc_prim_abstract_flop_0/prim_flop.sv:33";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending2) {
  GTEST_SKIP() << "prim_arbiter_tree is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:79: prim_arbiter_tree #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_arbiter_tree"), 79, 5), nullptr)
      << "prim_arbiter_tree at src/lowrisc_prim_all_0.1/rtl/prim_sram_arbiter.sv:79";
  // src/lowrisc_tlul_socket_m1_0.1/rtl/tlul_socket_m1.sv:185: prim_arbiter_tree #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_arbiter_tree"), 185, 5), nullptr)
      << "prim_arbiter_tree at src/lowrisc_tlul_socket_m1_0.1/rtl/tlul_socket_m1.sv:185";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending3) {
  GTEST_SKIP() << "prim_secded_22_16_enc is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_prim_ram_1p_adv_0.1/rtl/prim_ram_1p_adv.sv:135: prim_secded_22_16_enc u_enc (.in(wdata_i),
  // .out(wdata_d));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_22_16_enc"), 135, 7), nullptr)
      << "prim_secded_22_16_enc at src/lowrisc_prim_ram_1p_adv_0.1/rtl/prim_ram_1p_adv.sv:135";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending4) {
  GTEST_SKIP() << "prim_secded_22_16_dec is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_prim_ram_1p_adv_0.1/rtl/prim_ram_1p_adv.sv:136: prim_secded_22_16_dec u_dec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_secded_22_16_dec"), 136, 7), nullptr)
      << "prim_secded_22_16_dec at src/lowrisc_prim_ram_1p_adv_0.1/rtl/prim_ram_1p_adv.sv:136";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending5) {
  GTEST_SKIP() << "prim_alert_sender is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_ip_aes_0.6/rtl/aes.sv:115: prim_alert_sender #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_alert_sender"), 115, 5), nullptr)
      << "prim_alert_sender at src/lowrisc_ip_aes_0.6/rtl/aes.sv:115";
  // src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:409: prim_alert_sender #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_alert_sender"), 409, 5), nullptr)
      << "prim_alert_sender at src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:409";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares AsyncOn as an overridable "
                  "parameter; the override .AsyncOn(AsyncOn) is resolved against a localparam of the same name in the "
                  "instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:113: .AsyncOn(AsyncOn[k])
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AsyncOn"), 113, 7), nullptr)
      << "AsyncOn at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:113";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending6) {
  GTEST_SKIP() << "prim_alert_receiver is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:112: prim_alert_receiver #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_alert_receiver"), 112, 5), nullptr)
      << "prim_alert_receiver at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:112";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending7) {
  GTEST_SKIP() << "alert_handler_accu is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:152: alert_handler_accu i_accu (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("alert_handler_accu"), 152, 5), nullptr)
      << "alert_handler_accu at src/lowrisc_ip_alert_handler_component_0.1/rtl/alert_handler.sv:152";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending8) {
  GTEST_SKIP() << "flash_ctrl_info_cfg is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:642: flash_ctrl_info_cfg # (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("flash_ctrl_info_cfg"), 642, 7), nullptr)
      << "flash_ctrl_info_cfg at src/lowrisc_systems_flash_ctrl_0.1/rtl/autogen/flash_ctrl.sv:642";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending9) {
  GTEST_SKIP() << "prim_filter_ctr is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_ip_gpio_0.1/rtl/gpio.sv:37: prim_filter_ctr #(.Cycles(16)) filter (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_filter_ctr"), 37, 5), nullptr)
      << "prim_filter_ctr at src/lowrisc_ip_gpio_0.1/rtl/gpio.sv:37";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter2) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares DmemSizeByte as an "
                  "overridable parameter; the override .DmemSizeByte(DmemSizeByte) is resolved against a localparam of "
                  "the same name in the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:514: .DmemSizeByte(DmemSizeByte),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("DmemSizeByte"), 514, 7), nullptr)
      << "DmemSizeByte at src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:514";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter3) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares ImemSizeByte as an "
                  "overridable parameter; the override .ImemSizeByte(ImemSizeByte) is resolved against a localparam of "
                  "the same name in the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:515: .ImemSizeByte(ImemSizeByte)
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("ImemSizeByte"), 515, 7), nullptr)
      << "ImemSizeByte at src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:515";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending10) {
  GTEST_SKIP() << "otbn_core is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:512: otbn_core #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("otbn_core"), 512, 5), nullptr)
      << "otbn_core at src/lowrisc_ip_otbn_0.1/rtl/otbn.sv:512";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter4) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares AttrDw as an overridable "
                  "parameter; the override .AttrDw(AttrDw) is resolved against a localparam of the same name in the "
                  "instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:63: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 63, 5), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:63";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:76: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 76, 5), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:76";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:89: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 89, 5), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:89";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:108: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 108, 9), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:108";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:121: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 121, 9), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:121";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:136: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 136, 9), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:136";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:170: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 170, 9), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:170";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:183: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 183, 9), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:183";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:198: .AttrDw ( AttrDw ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AttrDw"), 198, 9), nullptr)
      << "AttrDw at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:198";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending11) {
  GTEST_SKIP() << "prim_pad_wrapper is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:107: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 107, 7), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:107";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:120: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 120, 7), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:120";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:135: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 135, 7), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:135";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:169: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 169, 7), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:169";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:182: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 182, 7), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:182";
  // src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:197: prim_pad_wrapper #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_pad_wrapper"), 197, 7), nullptr)
      << "prim_pad_wrapper at src/lowrisc_ip_padctrl_component_0.1/rtl/padring.sv:197";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter5) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares NEndpoints as an overridable "
                  "parameter; the override .NEndpoints(NEndpoints) is resolved against a localparam of the same name "
                  "in the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:478: .NEndpoints (NEndpoints),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("NEndpoints"), 478, 5), nullptr)
      << "NEndpoints at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:478";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter6) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares AVFifoWidth as an "
                  "overridable parameter; the override .AVFifoWidth(AVFifoWidth) is resolved against a localparam of "
                  "the same name in the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:479: .AVFifoWidth (AVFifoWidth),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("AVFifoWidth"), 479, 5), nullptr)
      << "AVFifoWidth at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:479";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter7) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares RXFifoWidth as an "
                  "overridable parameter; the override .RXFifoWidth(RXFifoWidth) is resolved against a localparam of "
                  "the same name in the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:480: .RXFifoWidth (RXFifoWidth),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("RXFifoWidth"), 480, 5), nullptr)
      << "RXFifoWidth at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:480";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter8) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares MaxPktSizeByte as an "
                  "overridable parameter; the override .MaxPktSizeByte(MaxPktSizeByte) is resolved against a "
                  "localparam of the same name in the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:481: .MaxPktSizeByte (MaxPktSizeByte),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("MaxPktSizeByte"), 481, 5), nullptr)
      << "MaxPktSizeByte at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:481";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter9) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares NBuf as an overridable "
                  "parameter; the override .NBuf(NBuf) is resolved against a localparam of the same name in the "
                  "instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:482: .NBuf (NBuf),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("NBuf"), 482, 5), nullptr)
      << "NBuf at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:482";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter10) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares SramAw as an overridable "
                  "parameter; the override .SramAw(SramAw) is resolved against a localparam of the same name in the "
                  "instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:483: .SramAw (SramAw)
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("SramAw"), 483, 5), nullptr)
      << "SramAw at src/lowrisc_ip_usbdev_0.1/rtl/usbdev.sv:483";
}

TEST_F(IncompTitanTest, DoesNotReportCannotOverrideLocalParameter11) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares MAX_PRIO as an overridable "
                  "parameter; the override .MAX_PRIO(MAX_PRIO) is resolved against a localparam of the same name in "
                  "the instantiating module instead of against the target (Sec 23.10.2)";
  // src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:262: .MAX_PRIO (MAX_PRIO)
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("MAX_PRIO"), 262, 7), nullptr)
      << "MAX_PRIO at src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:262";
}

TEST_F(IncompTitanTest, ReportsUnsupportedTypespecPending12) {
  GTEST_SKIP() << "rv_plic_target is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:260: rv_plic_target #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rv_plic_target"), 260, 5), nullptr)
      << "rv_plic_target at src/lowrisc_top_earlgrey_rv_plic_0.1/rtl/autogen/rv_plic.sv:260";
}

TEST_F(IncompTitanTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: assign mult1_res_uns = $unsigned(mult1_res);";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:161: assign mult1_res_uns = $unsigned(mult1_res);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mult1_res"), 161, 39), nullptr)
      << "mult1_res at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:161";
}

TEST_F(IncompTitanTest, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: assign mac_res_ext = $unsigned(mac_res_signed);";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:162: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 162, 39), nullptr)
      << "mac_res_signed at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:162";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:274: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 274, 39), nullptr)
      << "mac_res_signed at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:274";
}

TEST_F(IncompTitanTest, DoesNotReportSignedUnsignedPortConn3) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: summand2 = $unsigned(mult2_res);";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:195: summand2 = $unsigned(mult2_res);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mult2_res"), 195, 28), nullptr)
      << "mult2_res at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:195";
}

TEST_F(IncompTitanTest, DoesNotReportSignedUnsignedPortConn4) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: summand3 = $unsigned(mult3_res);";
  // src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:196: summand3 = $unsigned(mult3_res);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mult3_res"), 196, 28), nullptr)
      << "mult3_res at src/lowrisc_ibex_ibex_core_0.1/rtl/ibex_multdiv_fast.sv:196";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
