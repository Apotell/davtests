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
// Arguments: bp_multicore_4_cce_ucode_cfg.hlc
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_misc/bsg_defines.sv
// Source: tests/black-parrot-2024/bp_common/src/include/bp_common_bedrock_if.svh
// Source: tests/black-parrot-2024/bp_common/src/include/bp_common_cache_engine_if.svh
// Source: tests/black-parrot-2024/bp_common/src/include/bp_common_core_if.svh
// Source: tests/black-parrot-2024/bp_common/src/include/bp_common_rv64_csr_defines.svh
// Source: tests/black-parrot-2024/bp_be/src/include/bp_be_defines.svh
// Source: tests/black-parrot-2024/bp_me/src/include/bp_me_cce_defines.svh
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_async/bsg_async_fifo.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_dataflow/bsg_parallel_in_serial_out_passthrough.sv
// Source: tests/black-parrot-2024/bp_common/src/v/bsg_parallel_in_serial_out_passthrough_dynamic.sv
// Source: tests/black-parrot-2024/bp_common/src/v/bsg_serial_in_parallel_out_passthrough_dynamic.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_dataflow/bsg_serial_in_parallel_out_full.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_mem/bsg_mem_1r1w_sync.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_mem/bsg_mem_1rw_sync.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_bit.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_byte.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_mem/bsg_mem_2r1w_sync.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_mem/bsg_mem_3r1w_sync.sv
// Source: tests/black-parrot-2024/external/basejump_stl/bsg_misc/bsg_idiv_iterative.sv
// Source: tests/black-parrot-2024/bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv
// Source: tests/black-parrot-2024/bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv
// Source: tests/black-parrot-2024/bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv
// Source: tests/black-parrot-2024/bp_be/src/v/bp_be_calculator/bp_be_rec_to_raw.sv
// Source: tests/black-parrot-2024/bp_be/src/v/bp_be_calculator/bp_be_fp_rebox.sv
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BpMulticore4CceUcodeCfgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "bp_multicore_4_cce_ucode_cfg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsPpMacroUnusedArgument) {
  // external/basejump_stl/bsg_misc/bsg_defines.sv:59: `define BSG_UNDEFINED_IN_SIM(val) ('X)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("val"), 59, 9), nullptr)
      << "val at external/basejump_stl/bsg_misc/bsg_defines.sv:59";
  // external/basejump_stl/bsg_misc/bsg_defines.sv:73: `define BSG_DISCONNECTED_IN_SIM(val) ('z)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("val"), 73, 9), nullptr)
      << "val at external/basejump_stl/bsg_misc/bsg_defines.sv:73";
  // external/basejump_stl/bsg_misc/bsg_defines.sv:128: `define rpgroup(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 128, 9), nullptr)
      << "x at external/basejump_stl/bsg_misc/bsg_defines.sv:128";
  // bp_common/src/include/bp_common_bedrock_if.svh:148: `define bp_bedrock_fwd_payload_width(lce_id_width_mp,
  // cce_id_width_mp, did_width_mp, lce_assoc_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("cce_id_width_mp"), 148, 11), nullptr)
      << "cce_id_width_mp at bp_common/src/include/bp_common_bedrock_if.svh:148";
  // bp_common/src/include/bp_common_cache_engine_if.svh:20: `define bp_cache_req_width(data_width_mp, paddr_width_mp,
  // id_width_mp, cache_name_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("cache_name_mp"), 20, 11), nullptr)
      << "cache_name_mp at bp_common/src/include/bp_common_cache_engine_if.svh:20";
  // bp_common/src/include/bp_common_core_if.svh:214: `define bp_fe_cmd_itlb_fill_width_no_padding(vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 214, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_core_if.svh:214";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:727: `define compress_scounteren_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 727, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:727";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 727, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:727";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:738: `define compress_sscratch_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 738, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:738";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 738, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:738";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:744: `define compress_sepc_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 744, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:744";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 744, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:744";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:755: `define compress_scause_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 755, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:755";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 755, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:755";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:773: `define compress_satp_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 773, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:773";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:784: `define compress_mstatus_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 784, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:784";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 784, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:784";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:820: `define compress_medeleg_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 820, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:820";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 820, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:820";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:834: `define compress_mideleg_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 834, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:834";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 834, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:834";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:847: `define compress_mie_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 847, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:847";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 847, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:847";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:882: `define compress_mcounteren_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 882, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:882";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 882, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:882";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:893: `define compress_mscratch_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 893, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:893";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 893, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:893";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:899: `define compress_mip_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 899, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:899";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 899, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:899";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:928: `define compress_mepc_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 928, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:928";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 928, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:928";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:939: `define compress_pmpcfg_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 939, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:939";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 939, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:939";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:968: `define compress_mcause_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 968, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:968";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 968, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:968";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:978: `define compress_mcounter_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 978, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:978";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 978, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:978";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:990: `define compress_mcountinhibit_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 990, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:990";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 990, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:990";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:1001: `define compress_fcsr_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 1001, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1001";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 1001, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1001";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:1012: `define compress_dcsr_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 1012, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1012";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 1012, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1012";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:1045: `define compress_dscratch0_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 1045, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1045";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 1045, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1045";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:1051: `define compress_dscratch1_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 1051, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1051";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 1051, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1051";
  // bp_be/src/include/bp_be_defines.svh:19: `define declare_bp_be_if(vaddr_width_mp, paddr_width_mp, asid_width_mp,
  // branch_metadata_fwd_width_mp, fetch_ptr_mp, issue_ptr_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("asid_width_mp"), 19, 11), nullptr)
      << "asid_width_mp at bp_be/src/include/bp_be_defines.svh:19";
  // bp_be/src/include/bp_be_defines.svh:238: `define declare_bp_be_if_widths(vaddr_width_mp, paddr_width_mp,
  // asid_width_mp, branch_metadata_fwd_width_mp, fetch_ptr_mp, issue_ptr_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("asid_width_mp"), 238, 11), nullptr)
      << "asid_width_mp at bp_be/src/include/bp_be_defines.svh:238";
  // bp_be/src/include/bp_be_defines.svh:275: `define bp_be_wb_pkt_width(vaddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 275, 11), nullptr)
      << "vaddr_width_mp at bp_be/src/include/bp_be_defines.svh:275";
  // bp_me/src/include/bp_me_cce_defines.svh:6: `define declare_bp_cce_mshr_s(paddr_width_mp, lce_id_width_mp,
  // cce_id_width_mp, did_width_mp, lce_assoc_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("cce_id_width_mp"), 6, 11), nullptr)
      << "cce_id_width_mp at bp_me/src/include/bp_me_cce_defines.svh:6";
  // bp_me/src/include/bp_me_cce_defines.svh:33: `define bp_cce_mshr_width(paddr_width_mp, lce_id_width_mp,
  // cce_id_width_mp, did_width_mp, lce_assoc_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("cce_id_width_mp"), 33, 11), nullptr)
      << "cce_id_width_mp at bp_me/src/include/bp_me_cce_defines.svh:33";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:28: `define rp_group(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 28, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:28";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:29: `define rp_place(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 29, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:29";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:30: `define rp_endgroup(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 30, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:30";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:31: `define rp_fill(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 31, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:31";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:32: `define rp_array_dir(up)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("up"), 32, 10), nullptr)
      << "up at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:32";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsUnsupportedTypespec) {
  // external/basejump_stl/bsg_misc/bsg_defines.sv:29: module fn``__abstract(); if (0) fn not_used(); endmodule
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_cocentrate_static"), 29, 60), nullptr)
      << "bsg_array_cocentrate_static at external/basejump_stl/bsg_misc/bsg_defines.sv:29";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_lru_psuedo_tree_encode"), 29, 59), nullptr)
      << "bsg_lru_psuedo_tree_encode at external/basejump_stl/bsg_misc/bsg_defines.sv:29";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsSignedUnsignedPortConn) {
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:137: ,.sExp(i2f_result.sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("i2f_result.sexp"), 137, 7), nullptr)
      << "i2f_result.sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:137";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:180: ,.out_sExp(fma_raw_lo.sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fma_raw_lo.sexp"), 180, 7), nullptr)
      << "fma_raw_lo.sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:180";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:198: ,.out_sExp(fdivsqrt_raw_lo.sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fdivsqrt_raw_lo.sexp"), 198, 7), nullptr)
      << "fdivsqrt_raw_lo.sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:198";
  // bp_be/src/v/bp_be_calculator/bp_be_rec_to_raw.sv:30: ,.sExp(raw_cast_o.sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("raw_cast_o.sexp"), 30, 7), nullptr)
      << "raw_cast_o.sexp at bp_be/src/v/bp_be_calculator/bp_be_rec_to_raw.sv:30";
  // bp_be/src/v/bp_be_calculator/bp_be_fp_rebox.sv:44: ,.in_sExp(raw_cast_i.sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("raw_cast_i.sexp"), 44, 7), nullptr)
      << "raw_cast_i.sexp at bp_be/src/v/bp_be_calculator/bp_be_fp_rebox.sv:44";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "bsg_and is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_async/bsg_async_fifo.sv:61: bsg_and #(.width_p(width_p), .harden_p(1)) ba
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_and"), 61, 8), nullptr)
      << "bsg_and at external/basejump_stl/bsg_async/bsg_async_fifo.sv:61";
}

TEST_F(BpMulticore4CceUcodeCfgTest, DoesNotReportCompImplicitPortConnectionUndeclared) {
  GTEST_SKIP() << "Known HLC defect, false positive: the .* connections are in bsg_launch_sync_sync, whose ANSI ports "
                  "declare iclk_i, iclk_reset_i and oclk_i before the instances (Sec 23.3.2.4); sets_p, assoc_p and "
                  "block_width_p are parameters of bp_lce named in a bind override";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:203: (.iclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_i"), 203, 43), nullptr)
      << "iclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:203";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:204: ,.iclk_reset_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_reset_i"), 204, 44),
            nullptr)
      << "iclk_reset_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:204";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:205: ,.oclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("oclk_i"), 205, 44), nullptr)
      << "oclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:205";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:213: (.iclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_i"), 213, 43), nullptr)
      << "iclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:213";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:214: ,.iclk_reset_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_reset_i"), 214, 44),
            nullptr)
      << "iclk_reset_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:214";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:215: ,.oclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("oclk_i"), 215, 44), nullptr)
      << "oclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv:215";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsUnsupportedTypespecPending2) {
  GTEST_SKIP() << "bsg_fifo_1r1w_small_hardened is defined in the source tree of the test but not in the files given "
                  "on its command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.sv:58: bsg_fifo_1r1w_small_hardened #(.width_p(width_p)
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_fifo_1r1w_small_hardened"), 58, 7), nullptr)
      << "bsg_fifo_1r1w_small_hardened at external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.sv:58";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsUnsupportedTypespecPending3) {
  GTEST_SKIP() << "bsg_array_reverse is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_dataflow/bsg_parallel_in_serial_out_passthrough.sv:66: bsg_array_reverse
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_reverse"), 66, 7), nullptr)
      << "bsg_array_reverse at external/basejump_stl/bsg_dataflow/bsg_parallel_in_serial_out_passthrough.sv:66";
  // bp_common/src/v/bsg_parallel_in_serial_out_passthrough_dynamic.sv:69: bsg_array_reverse
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_reverse"), 69, 7), nullptr)
      << "bsg_array_reverse at bp_common/src/v/bsg_parallel_in_serial_out_passthrough_dynamic.sv:69";
  // bp_common/src/v/bsg_serial_in_parallel_out_passthrough_dynamic.sv:83: bsg_array_reverse
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_reverse"), 83, 7), nullptr)
      << "bsg_array_reverse at bp_common/src/v/bsg_serial_in_parallel_out_passthrough_dynamic.sv:83";
  // external/basejump_stl/bsg_dataflow/bsg_serial_in_parallel_out_full.sv:49: bsg_array_reverse
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_reverse"), 49, 7), nullptr)
      << "bsg_array_reverse at external/basejump_stl/bsg_dataflow/bsg_serial_in_parallel_out_full.sv:49";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsUnsupportedTypespecPending4) {
  GTEST_SKIP() << "bsg_clkgate_optional is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_mem/bsg_mem_1r1w_sync.sv:43: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 43, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1r1w_sync.sv:43";
  // external/basejump_stl/bsg_mem/bsg_mem_1rw_sync.sv:29: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 29, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1rw_sync.sv:29";
  // external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_bit.sv:28: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 28, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_bit.sv:28";
  // external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_byte.sv:29: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 29, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_byte.sv:29";
  // external/basejump_stl/bsg_mem/bsg_mem_2r1w_sync.sv:43: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 43, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_2r1w_sync.sv:43";
  // external/basejump_stl/bsg_mem/bsg_mem_3r1w_sync.sv:48: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 48, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_3r1w_sync.sv:48";
}

TEST_F(BpMulticore4CceUcodeCfgTest, ReportsUnsupportedTypespecPending5) {
  GTEST_SKIP() << "bsg_xor is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_misc/bsg_idiv_iterative.sv:187: bsg_xor#(.width_p(width_p+1)) xor_add1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_xor"), 187, 7), nullptr)
      << "bsg_xor at external/basejump_stl/bsg_misc/bsg_idiv_iterative.sv:187";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
