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
  // Sampled: 52 more reports of this diagnostic are not checked here.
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
