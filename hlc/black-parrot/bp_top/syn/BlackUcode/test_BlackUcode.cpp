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
// Arguments: BlackUcode.hlc
// Source: tests/black-parrot/external/basejump_stl/bsg_misc/bsg_defines.v
// Source: tests/black-parrot/external/basejump_stl/bsg_async/bsg_launch_sync_sync.v
// Source: tests/black-parrot/bp_common/src/include/bp_common_core_if.svh
// Source: tests/black-parrot/bp_common/src/include/bp_common_bedrock_if.svh
// Source: tests/black-parrot/bp_common/src/include/bp_common_rv64_csr_defines.svh
// Source: tests/black-parrot/bp_be/src/include/bp_be_defines.svh
// Source: tests/black-parrot/bp_fe/src/include/bp_fe_defines.svh
// Source: tests/black-parrot/external/basejump_stl/bsg_tag/bsg_tag.vh
// Source: tests/black-parrot/external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.v
// Source: tests/black-parrot/external/basejump_stl/bsg_dataflow/bsg_parallel_in_serial_out.v
// Source: tests/black-parrot/external/basejump_stl/bsg_dataflow/bsg_serial_in_parallel_out_full.v
// Source: tests/black-parrot/external/basejump_stl/bsg_mem/bsg_mem_1r1w_sync.v
// Source: tests/black-parrot/external/basejump_stl/bsg_mem/bsg_mem_1rw_sync.v
// Source: tests/black-parrot/external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_bit.v
// Source: tests/black-parrot/external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_byte.v
// Source: tests/black-parrot/external/basejump_stl/bsg_mem/bsg_mem_2r1w_sync.v
// Source: tests/black-parrot/external/basejump_stl/bsg_mem/bsg_mem_3r1w_sync.v
// Source: tests/black-parrot/generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv
// Source: tests/black-parrot/bp_me/test/common/bp_nonsynth_dram.sv
// Source: tests/black-parrot/bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv
// Source: tests/black-parrot/bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv
// Source: tests/black-parrot/bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv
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

class BlackUcodeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BlackUcode.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BlackUcodeTest, ReportsPpMacroUnusedArgument) {
  // external/basejump_stl/bsg_misc/bsg_defines.v:43: `define BSG_UNDEFINED_IN_SIM(val) ('X)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("val"), 43, 9), nullptr)
      << "val at external/basejump_stl/bsg_misc/bsg_defines.v:43";
  // external/basejump_stl/bsg_misc/bsg_defines.v:47: `define BSG_HIDE_FROM_VERILATOR(val)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("val"), 47, 9), nullptr)
      << "val at external/basejump_stl/bsg_misc/bsg_defines.v:47";
  // external/basejump_stl/bsg_misc/bsg_defines.v:97: `define rpgroup(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 97, 9), nullptr)
      << "x at external/basejump_stl/bsg_misc/bsg_defines.v:97";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:28: `define rp_group(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 28, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:28";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:29: `define rp_place(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 29, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:29";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:30: `define rp_endgroup(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 30, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:30";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:31: `define rp_fill(x)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("x"), 31, 10), nullptr)
      << "x at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:31";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:32: `define rp_array_dir(up)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("up"), 32, 10), nullptr)
      << "up at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:32";
  // bp_common/src/include/bp_common_core_if.svh:200: `define bp_fe_cmd_reset_operands_width(vaddr_width_mp,
  // paddr_width_mp, asid_width_mp, branch_metadata_fwd_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 200, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_core_if.svh:200";
  // bp_common/src/include/bp_common_core_if.svh:203: `define bp_fe_cmd_pc_redirect_operands_width(vaddr_width_mp,
  // paddr_width_mp, asid_width_mp, branch_metadata_fwd_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 203, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_core_if.svh:203";
  // bp_common/src/include/bp_common_core_if.svh:206: `define bp_fe_cmd_attaboy_width(vaddr_width_mp, paddr_width_mp,
  // asid_width_mp, branch_metadata_fwd_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 206, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_core_if.svh:206";
  // bp_common/src/include/bp_common_core_if.svh:209: `define bp_fe_cmd_itlb_map_width(vaddr_width_mp, paddr_width_mp,
  // asid_width_mp, branch_metadata_fwd_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 209, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_core_if.svh:209";
  // bp_common/src/include/bp_common_bedrock_if.svh:197: `define declare_bp_bedrock_if_widths(addr_width_mp,
  // payload_width_mp, data_width_mp, lce_id_width_mp, lce_assoc_mp, name_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("lce_id_width_mp"), 197, 11), nullptr)
      << "lce_id_width_mp at bp_common/src/include/bp_common_bedrock_if.svh:197";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("lce_assoc_mp"), 197, 11), nullptr)
      << "lce_assoc_mp at bp_common/src/include/bp_common_bedrock_if.svh:197";
  // bp_common/src/include/bp_common_bedrock_if.svh:206: `define declare_bp_bedrock_if(addr_width_mp, payload_width_mp,
  // data_width_mp, lce_id_width_mp, lce_assoc_mp, name_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("lce_id_width_mp"), 206, 11), nullptr)
      << "lce_id_width_mp at bp_common/src/include/bp_common_bedrock_if.svh:206";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("lce_assoc_mp"), 206, 11), nullptr)
      << "lce_assoc_mp at bp_common/src/include/bp_common_bedrock_if.svh:206";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:708: `define compress_scounteren_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 708, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:708";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 708, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:708";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:719: `define compress_sscratch_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 719, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:719";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 719, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:719";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:733: `define compress_scause_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 733, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:733";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 733, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:733";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:751: `define compress_satp_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 751, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:751";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:762: `define compress_mstatus_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 762, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:762";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 762, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:762";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:798: `define compress_medeleg_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 798, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:798";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 798, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:798";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:812: `define compress_mideleg_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 812, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:812";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 812, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:812";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:825: `define compress_mie_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 825, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:825";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 825, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:825";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:860: `define compress_mcounteren_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 860, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:860";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 860, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:860";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:871: `define compress_mscratch_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 871, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:871";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 871, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:871";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:877: `define compress_mip_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 877, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:877";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 877, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:877";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:912: `define compress_pmpcfg_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 912, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:912";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 912, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:912";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:941: `define compress_mcause_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 941, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:941";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 941, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:941";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:951: `define compress_mcounter_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 951, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:951";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 951, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:951";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:963: `define compress_mcountinhibit_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 963, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:963";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 963, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:963";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:974: `define compress_fcsr_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 974, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:974";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 974, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:974";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:985: `define compress_dcsr_s(data_cast_mp, vaddr_width_mp,
  // paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 985, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:985";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 985, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:985";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:1017: `define compress_dscratch0_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 1017, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1017";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 1017, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1017";
  // bp_common/src/include/bp_common_rv64_csr_defines.svh:1023: `define compress_dscratch1_s(data_cast_mp,
  // vaddr_width_mp, paddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 1023, 11), nullptr)
      << "vaddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1023";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("paddr_width_mp"), 1023, 11), nullptr)
      << "paddr_width_mp at bp_common/src/include/bp_common_rv64_csr_defines.svh:1023";
  // bp_be/src/include/bp_be_defines.svh:17: `define declare_bp_be_internal_if_structs(vaddr_width_mp, paddr_width_mp,
  // asid_width_mp, branch_metadata_fwd_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("asid_width_mp"), 17, 11), nullptr)
      << "asid_width_mp at bp_be/src/include/bp_be_defines.svh:17";
  // bp_be/src/include/bp_be_defines.svh:217: `define bp_be_issue_pkt_width(vaddr_width_mp,
  // branch_metadata_fwd_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 217, 11), nullptr)
      << "vaddr_width_mp at bp_be/src/include/bp_be_defines.svh:217";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("branch_metadata_fwd_width_mp"), 217, 11),
            nullptr)
      << "branch_metadata_fwd_width_mp at bp_be/src/include/bp_be_defines.svh:217";
  // bp_be/src/include/bp_be_defines.svh:249: `define bp_be_wb_pkt_width(vaddr_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 249, 11), nullptr)
      << "vaddr_width_mp at bp_be/src/include/bp_be_defines.svh:249";
  // bp_fe/src/include/bp_fe_defines.svh:48: `define declare_bp_fe_pc_gen_stage_s(vaddr_width_mp, ghist_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 48, 11), nullptr)
      << "vaddr_width_mp at bp_fe/src/include/bp_fe_defines.svh:48";
  // bp_fe/src/include/bp_fe_defines.svh:62: `define bp_fe_pred_width(vaddr_width_mp, ghist_width_mp)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vaddr_width_mp"), 62, 11), nullptr)
      << "vaddr_width_mp at bp_fe/src/include/bp_fe_defines.svh:62";
  // external/basejump_stl/bsg_tag/bsg_tag.vh:55: `define bsg_tag_max_packet_len(PARAM_els,PARAM_lg_width) ((1 <<
  // (PARAM_lg_width)) - 1 + $bits(bsg_tag_header_s))
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("PARAM_els"), 55, 9), nullptr)
      << "PARAM_els at external/basejump_stl/bsg_tag/bsg_tag.vh:55";
}

TEST_F(BlackUcodeTest, ReportsUnsupportedTypespec) {
  // generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:82: bsg_nonsynth_reset_gen
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_nonsynth_reset_gen"), 82, 3), nullptr)
      << "bsg_nonsynth_reset_gen at generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:82";
  // generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:101: bsg_nonsynth_reset_gen
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_nonsynth_reset_gen"), 101, 3), nullptr)
      << "bsg_nonsynth_reset_gen at generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:101";
}

TEST_F(BlackUcodeTest, ReportsSignedUnsignedPortConn) {
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:242: ,.sExp(frs1_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("frs1_sexp"), 242, 7), nullptr)
      << "frs1_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:242";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:270: ,.sExp(frs2_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("frs2_sexp"), 270, 7), nullptr)
      << "frs2_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:270";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:325: ,.in_sExp(frs1_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("frs1_sexp"), 325, 7), nullptr)
      << "frs1_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv:325";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:126: ,.out_sExp(fma_out_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fma_out_sexp"), 126, 7), nullptr)
      << "fma_out_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:126";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:147: ,.in_sExp(fma_out_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fma_out_sexp"), 147, 7), nullptr)
      << "fma_out_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:147";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:170: ,.in_sExp(fma_out_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fma_out_sexp"), 170, 7), nullptr)
      << "fma_out_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv:170";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:127: ,.out_sExp(fdivsqrt_out_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fdivsqrt_out_sexp"), 127, 7), nullptr)
      << "fdivsqrt_out_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:127";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:188: ,.in_sExp(fdivsqrt_out_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fdivsqrt_out_sexp"), 188, 7), nullptr)
      << "fdivsqrt_out_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:188";
  // bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:211: ,.in_sExp(fdivsqrt_out_sexp)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("fdivsqrt_out_sexp"), 211, 7), nullptr)
      << "fdivsqrt_out_sexp at bp_be/src/v/bp_be_calculator/bp_be_pipe_long.sv:211";
}

TEST_F(BlackUcodeTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "bsg_fifo_1r1w_small_hardened is defined in the source tree of the test but not in the files given "
                  "on its command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.v:57: bsg_fifo_1r1w_small_hardened #(.width_p(width_p)
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_fifo_1r1w_small_hardened"), 57, 7), nullptr)
      << "bsg_fifo_1r1w_small_hardened at external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.v:57";
}

TEST_F(BlackUcodeTest, ReportsUnsupportedTypespecPending2) {
  GTEST_SKIP() << "bsg_array_reverse is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_dataflow/bsg_parallel_in_serial_out.v:49: bsg_array_reverse
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_reverse"), 49, 9), nullptr)
      << "bsg_array_reverse at external/basejump_stl/bsg_dataflow/bsg_parallel_in_serial_out.v:49";
  // external/basejump_stl/bsg_dataflow/bsg_serial_in_parallel_out_full.v:49: bsg_array_reverse
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_array_reverse"), 49, 7), nullptr)
      << "bsg_array_reverse at external/basejump_stl/bsg_dataflow/bsg_serial_in_parallel_out_full.v:49";
}

TEST_F(BlackUcodeTest, ReportsUnsupportedTypespecPending3) {
  GTEST_SKIP() << "bsg_clkgate_optional is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // external/basejump_stl/bsg_mem/bsg_mem_1r1w_sync.v:41: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 41, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1r1w_sync.v:41";
  // external/basejump_stl/bsg_mem/bsg_mem_1rw_sync.v:29: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 29, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1rw_sync.v:29";
  // external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_bit.v:28: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 28, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_bit.v:28";
  // external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_byte.v:29: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 29, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_1rw_sync_mask_write_byte.v:29";
  // external/basejump_stl/bsg_mem/bsg_mem_2r1w_sync.v:43: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 43, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_2r1w_sync.v:43";
  // external/basejump_stl/bsg_mem/bsg_mem_3r1w_sync.v:48: bsg_clkgate_optional icg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bsg_clkgate_optional"), 48, 8), nullptr)
      << "bsg_clkgate_optional at external/basejump_stl/bsg_mem/bsg_mem_3r1w_sync.v:48";
}

TEST_F(BlackUcodeTest, ReportsUnsupportedTypespecPending4) {
  GTEST_SKIP() << "bp_ddr is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // bp_me/test/common/bp_nonsynth_dram.sv:45: bp_ddr
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_ddr"), 45, 7), nullptr)
      << "bp_ddr at bp_me/test/common/bp_nonsynth_dram.sv:45";
}

TEST_F(BlackUcodeTest, DoesNotReportCompImplicitPortConnectionUndeclared) {
  GTEST_SKIP() << "Known HLC defect, false positive: the .* connections are in bsg_launch_sync_sync, whose ANSI ports "
                  "declare iclk_i, iclk_reset_i and oclk_i before the instances (Sec 23.3.2.4); sets_p, assoc_p and "
                  "block_width_p are parameters of bp_lce named in a bind override";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:205: (.iclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_i"), 205, 43), nullptr)
      << "iclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:205";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:206: ,.iclk_reset_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_reset_i"), 206, 44),
            nullptr)
      << "iclk_reset_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:206";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:207: ,.oclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("oclk_i"), 207, 44), nullptr)
      << "oclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:207";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:215: (.iclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_i"), 215, 43), nullptr)
      << "iclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:215";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:216: ,.iclk_reset_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("iclk_reset_i"), 216, 44),
            nullptr)
      << "iclk_reset_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:216";
  // external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:217: ,.oclk_i
  EXPECT_EQ(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("oclk_i"), 217, 44), nullptr)
      << "oclk_i at external/basejump_stl/bsg_async/bsg_launch_sync_sync.v:217";
}

TEST_F(BlackUcodeTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: the .* connections are in bsg_launch_sync_sync, whose ANSI ports "
                  "declare iclk_i, iclk_reset_i and oclk_i before the instances (Sec 23.3.2.4); sets_p, assoc_p and "
                  "block_width_p are parameters of bp_lce named in a bind override";
  // generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:589: ,.sets_p(sets_p)
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("sets_p"), 589, 26), nullptr)
      << "sets_p at generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:589";
  // generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:590: ,.assoc_p(assoc_p)
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("assoc_p"), 590, 27), nullptr)
      << "assoc_p at generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:590";
  // generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:591: ,.block_width_p(block_width_p)
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("block_width_p"), 591, 33), nullptr)
      << "block_width_p at generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv:591";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
