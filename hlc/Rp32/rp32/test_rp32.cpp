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
  // Sampled: 8 more reports of this diagnostic are not checked here.
}

TEST_F(Rp32Test, ReportsCompUndefinedPackage) {
  // hdl/rtl/core/r5p_core.sv:258: import riscv_isa_c_pkg::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("riscv_isa_c_pkg"), 258, 10), nullptr)
      << "riscv_isa_c_pkg at hdl/rtl/core/r5p_core.sv:258";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
