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
// Arguments: rp32.hlc
// Source: tests/Rp32/hdl/rtl/soc/r5p_soc_top.sv
// Source: tests/Rp32/hdl/rtl/soc/r5p_soc_gpio.sv
// Source: tests/Rp32/hdl/rtl/core/r5p_gpr.sv
// Source: tests/Rp32/hdl/rtl/core/r5p_core.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedPackage: a package import shall name a declared package (Sec 26.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Rp32Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "rp32.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Rp32Test, ReportsUnsupportedTypespec) {
  // hdl/rtl/soc/r5p_soc_top.sv:147: xpm_memory_spram #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("xpm_memory_spram"), 147, 3), nullptr)
      << "xpm_memory_spram at hdl/rtl/soc/r5p_soc_top.sv:147";
  // hdl/rtl/soc/r5p_soc_top.sv:192: xpm_memory_spram #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("xpm_memory_spram"), 192, 3), nullptr)
      << "xpm_memory_spram at hdl/rtl/soc/r5p_soc_top.sv:192";
  // hdl/rtl/soc/r5p_soc_top.sv:238: blk_mem_gen_0 imem (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("blk_mem_gen_0"), 238, 3), nullptr)
      << "blk_mem_gen_0 at hdl/rtl/soc/r5p_soc_top.sv:238";
  // hdl/rtl/soc/r5p_soc_top.sv:249: blk_mem_gen_0 dmem (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("blk_mem_gen_0"), 249, 3), nullptr)
      << "blk_mem_gen_0 at hdl/rtl/soc/r5p_soc_top.sv:249";
  // hdl/rtl/soc/r5p_soc_top.sv:263: rom32x4096 imem (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("rom32x4096"), 263, 3), nullptr)
      << "rom32x4096 at hdl/rtl/soc/r5p_soc_top.sv:263";
  // hdl/rtl/soc/r5p_soc_top.sv:277: ram32x4096 dmem (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ram32x4096"), 277, 3), nullptr)
      << "ram32x4096 at hdl/rtl/soc/r5p_soc_top.sv:277";
  // hdl/rtl/soc/r5p_soc_top.sv:293: pmi_ram_dp #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pmi_ram_dp"), 293, 3), nullptr)
      << "pmi_ram_dp at hdl/rtl/soc/r5p_soc_top.sv:293";
  // hdl/rtl/soc/r5p_soc_top.sv:325: pmi_ram_dp_be #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pmi_ram_dp_be"), 325, 3), nullptr)
      << "pmi_ram_dp_be at hdl/rtl/soc/r5p_soc_top.sv:325";
  // hdl/rtl/soc/r5p_soc_gpio.sv:54: xpm_cdc_array_single #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("xpm_cdc_array_single"), 54, 5), nullptr)
      << "xpm_cdc_array_single at hdl/rtl/soc/r5p_soc_gpio.sv:54";
  // hdl/rtl/core/r5p_gpr.sv:56: xpm_memory_dpdistram #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("xpm_memory_dpdistram"), 56, 3), nullptr)
      << "xpm_memory_dpdistram at hdl/rtl/core/r5p_gpr.sv:56";
  // hdl/rtl/core/r5p_gpr.sv:99: dist_mem_gen_0 gpr [2:1] (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dist_mem_gen_0"), 99, 3), nullptr)
      << "dist_mem_gen_0 at hdl/rtl/core/r5p_gpr.sv:99";
  // hdl/rtl/core/r5p_gpr.sv:111: gpr32x32 gpr [2:1] (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("gpr32x32"), 111, 3), nullptr)
      << "gpr32x32 at hdl/rtl/core/r5p_gpr.sv:111";
  // hdl/rtl/core/r5p_gpr.sv:126: pmi_distributed_dpram #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pmi_distributed_dpram"), 126, 3), nullptr)
      << "pmi_distributed_dpram at hdl/rtl/core/r5p_gpr.sv:126";
}

TEST_F(Rp32Test, ReportsCompUndefinedPackage) {
  // hdl/rtl/core/r5p_core.sv:258: import riscv_isa_c_pkg::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("riscv_isa_c_pkg"), 258, 10), nullptr)
      << "riscv_isa_c_pkg at hdl/rtl/core/r5p_core.sv:258";
}

TEST_F(Rp32Test, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "r5p_mdu is defined in the source tree of the test but not in the files given on its command line; "
                  "the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // hdl/rtl/core/r5p_core.sv:333: r5p_mdu #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("r5p_mdu"), 333, 3), nullptr)
      << "r5p_mdu at hdl/rtl/core/r5p_core.sv:333";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
