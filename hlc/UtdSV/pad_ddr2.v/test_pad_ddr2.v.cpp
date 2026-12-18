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
// Arguments: pad_ddr2.v.hlc
// Source: tests/UtdSV/pad_ddr2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadDdr2VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pad_ddr2.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadDdr2VTest, ReportsUnsupportedTypespec) {
  // line 147: bw_io_ddr_impctl_pulldown ddr2_impctl_pulldown (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_ddr_impctl_pulldown"), 147, 1), nullptr)
      << "bw_io_ddr_impctl_pulldown at line 147";
  // line 168: bw_io_ddr_impctl_pullup ddr2_impctl_pullup (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_ddr_impctl_pullup"), 168, 1), nullptr)
      << "bw_io_ddr_impctl_pullup at line 168";
  // line 195: bw_iodll_code_adjust ddr2_iodll_code_adjust (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_iodll_code_adjust"), 195, 1), nullptr)
      << "bw_iodll_code_adjust at line 195";
  // line 207: bw_iodll ddr2_master_dll (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_iodll"), 207, 1), nullptr)
      << "bw_iodll at line 207";
  // line 223: bw_clk_cl_ddr_ddr pad_ddr2_header (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_ddr_ddr"), 223, 1), nullptr)
      << "bw_clk_cl_ddr_ddr at line 223";
  // line 238: bw_u1_buf_40x I223 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 238, 1), nullptr)
      << "bw_u1_buf_40x at line 238";
  // line 241: ddr_ch ddr2_ddr_ch (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr_ch"), 241, 1), nullptr)
      << "ddr_ch at line 241";
  // line 311: bw_u1_buf_40x I225 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 311, 1), nullptr)
      << "bw_u1_buf_40x at line 311";
  // line 314: bw_u1_scanl_2x lockup_latch(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 314, 1), nullptr)
      << "bw_u1_scanl_2x at line 314";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
