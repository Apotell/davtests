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
// Arguments: pad_ddr0.v.hlc
// Source: tests/UtdSV/pad_ddr0.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadDdr0VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pad_ddr0.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadDdr0VTest, ReportsUnsupportedTypespec) {
  // line 150: bw_clk_cl_ddr_ddr pad_ddr0_header (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_ddr_ddr"), 150, 1), nullptr)
      << "bw_clk_cl_ddr_ddr at line 150";
  // line 165: ddr_ch ddr0_ddr_ch (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr_ch"), 165, 1), nullptr)
      << "ddr_ch at line 165";
  // line 235: bw_io_ddr_impctl_pulldown ddr0_impctl_pulldown (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_ddr_impctl_pulldown"), 235, 1), nullptr)
      << "bw_io_ddr_impctl_pulldown at line 235";
  // line 263: bw_iodll_code_adjust ddr0_iodll_code_adjust (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_iodll_code_adjust"), 263, 1), nullptr)
      << "bw_iodll_code_adjust at line 263";
  // line 275: bw_iodll ddr0_master_dll (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_iodll"), 275, 1), nullptr)
      << "bw_iodll at line 275";
  // line 291: bw_io_ddr_impctl_pullup ddr0_impctl_pullup (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_ddr_impctl_pullup"), 291, 1), nullptr)
      << "bw_io_ddr_impctl_pullup at line 291";
  // line 312: bw_u1_buf_40x I223 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 312, 1), nullptr)
      << "bw_u1_buf_40x at line 312";
  // line 315: bw_u1_buf_40x I225 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 315, 1), nullptr)
      << "bw_u1_buf_40x at line 315";
  // line 318: bw_u1_scanl_2x lockup_latch(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 318, 1), nullptr)
      << "bw_u1_scanl_2x at line 318";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
