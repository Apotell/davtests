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
// Arguments: cv64a6_imafdc_sv39_hpdcache.hlc
// Source: tests/cva6/core/include/rvfi_types.svh
// Source: tests/cva6/core/include/cvxif_types.svh
// Source: tests/cva6/core/cvfpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Cv64a6ImafdcSv39HpdcacheTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cv64a6_imafdc_sv39_hpdcache.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsPpMacroUnusedArgument) {
  // core/include/rvfi_types.svh:38: `define RVFI_CSR_T(Cfg, rvfi_csr_elmt_t) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 38, 9), nullptr)
      << "Cfg at core/include/rvfi_types.svh:38";
  // core/include/cvxif_types.svh:10: `define X_COMPRESSED_REQ_T(Cfg, hartid_t) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 10, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:10";
  // core/include/cvxif_types.svh:14: `define X_COMPRESSED_RESP_T(Cfg) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 14, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:14";
  // core/include/cvxif_types.svh:19: `define X_ISSUE_REQ_T(Cfg, hartid_t, id_t) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 19, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:19";
  // core/include/cvxif_types.svh:24: `define X_ISSUE_RESP_T(Cfg, writeregflags_t, readregflags_t) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 24, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:24";
  // Sampled: 3 more reports of this diagnostic are not checked here.
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsSignedUnsignedPortConn) {
  // core/cvfpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv:159: .Exp_in_DI (Exp_z_D ),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("Exp_z_D"), 159, 4), nullptr)
      << "Exp_z_D at core/cvfpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv:159";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
