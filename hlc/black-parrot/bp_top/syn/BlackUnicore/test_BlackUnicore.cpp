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
// Arguments: BlackUnicore.hlc
// Source: tests/black-parrot/external/basejump_stl/bsg_misc/bsg_defines.v
// Source: tests/black-parrot/external/basejump_stl/bsg_async/bsg_launch_sync_sync.v
// Source: tests/black-parrot/bp_be/src/v/bp_be_calculator/bp_be_pipe_aux.sv
// Source: tests/black-parrot/bp_be/src/v/bp_be_calculator/bp_be_pipe_fma.sv
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BlackUnicoreTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BlackUnicore.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BlackUnicoreTest, ReportsPpMacroUnusedArgument) {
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
  // Sampled: 55 more reports of this diagnostic are not checked here.
}

TEST_F(BlackUnicoreTest, ReportsSignedUnsignedPortConn) {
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
  // Sampled: 4 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
