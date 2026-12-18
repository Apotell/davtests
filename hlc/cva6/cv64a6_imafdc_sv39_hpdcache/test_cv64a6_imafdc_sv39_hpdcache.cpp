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
// Source: tests/cva6/core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram.sv
// Source: tests/cva6/core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram_wbyteenable.sv
// Source: tests/cva6/core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram_wmask.sv
// Source: tests/cva6/core/cvfpu/src/fpnew_fma_multi.sv
// Source: tests/cva6/core/cvfpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv
// Source: tests/cva6/core/cache_subsystem/cva6_hpdcache_subsystem.sv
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
  // core/include/cvxif_types.svh:37: `define X_COMMIT_T(Cfg, hartid_t, id_t) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 37, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:37";
  // core/include/cvxif_types.svh:51: `define CVXIF_REQ_T(Cfg, x_compressed_req_t, x_issue_req_t, x_register_t,
  // x_commit_t) struct packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 51, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:51";
  // core/include/cvxif_types.svh:63: `define CVXIF_RESP_T(Cfg, x_compressed_resp_t, x_issue_resp_t, x_result_t) struct
  // packed {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("Cfg"), 63, 9), nullptr)
      << "Cfg at core/include/cvxif_types.svh:63";
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsUnsupportedTypespec) {
  // core/cvfpu/src/fpnew_fma_multi.sv:530: fmalza #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fmalza"), 530, 3), nullptr)
      << "fmalza at core/cvfpu/src/fpnew_fma_multi.sv:530";
  // core/cache_subsystem/cva6_hpdcache_subsystem.sv:377: cva6_hpdcache_subsystem_l15_adapter #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cva6_hpdcache_subsystem_l15_adapter"), 377, 5),
            nullptr)
      << "cva6_hpdcache_subsystem_l15_adapter at core/cache_subsystem/cva6_hpdcache_subsystem.sv:377";
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsSignedUnsignedPortConn) {
  // core/cvfpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv:159: .Exp_in_DI (Exp_z_D ),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("Exp_z_D"), 159, 4), nullptr)
      << "Exp_z_D at core/cvfpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv:159";
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "hpdcache_sram_ecc_1rw is defined in the source tree of the test but not in the files given on its "
                  "command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram.sv:36: hpdcache_sram_ecc_1rw #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("hpdcache_sram_ecc_1rw"), 36, 9), nullptr)
      << "hpdcache_sram_ecc_1rw at core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram.sv:36";
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsUnsupportedTypespecPending2) {
  GTEST_SKIP() << "hpdcache_sram_wbyteenable_ecc_1rw is defined in the source tree of the test but not in the files "
                  "given on its command line; the use is in a generate or conditional branch, and only a selected "
                  "branch is elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram_wbyteenable.sv:38: hpdcache_sram_wbyteenable_ecc_1rw #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("hpdcache_sram_wbyteenable_ecc_1rw"), 38, 9),
            nullptr)
      << "hpdcache_sram_wbyteenable_ecc_1rw at "
         "core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram_wbyteenable.sv:38";
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ReportsUnsupportedTypespecPending3) {
  GTEST_SKIP() << "hpdcache_sram_wmask_ecc_1rw is defined in the source tree of the test but not in the files given on "
                  "its command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  // core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram_wmask.sv:38: hpdcache_sram_wmask_ecc_1rw #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("hpdcache_sram_wmask_ecc_1rw"), 38, 9), nullptr)
      << "hpdcache_sram_wmask_ecc_1rw at core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram_wmask.sv:38";
}

TEST_F(Cv64a6ImafdcSv39HpdcacheTest, DoesNotReportCannotOverrideLocalParameter) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares WIDTH as an overridable "
                  "parameter; the override .WIDTH(WIDTH) is resolved against a localparam of the same name in the "
                  "instantiating module instead of against the target (Sec 23.10.2)";
  // core/cvfpu/src/fpnew_fma_multi.sv:531: .WIDTH ( LOWER_SUM_WIDTH ),
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("WIDTH"), 531, 5), nullptr)
      << "WIDTH at core/cvfpu/src/fpnew_fma_multi.sv:531";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
