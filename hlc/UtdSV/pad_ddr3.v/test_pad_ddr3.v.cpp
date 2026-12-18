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
// Arguments: pad_ddr3.v.hlc
// Source: tests/UtdSV/pad_ddr3.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadDdr3VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pad_ddr3.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadDdr3VTest, ReportsUnsupportedTypespec) {
  // line 127: ddr_ch_b ddr3_ddr_ch_b (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ddr_ch_b"), 127, 1), nullptr)
      << "ddr_ch_b at line 127";
  // line 197: bw_clk_cl_ddr_ddr pad_ddr3_header (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_ddr_ddr"), 197, 1), nullptr)
      << "bw_clk_cl_ddr_ddr at line 197";
  // line 218: bw_iodll_code_adjust ddr3_iodll_code_adjust (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_iodll_code_adjust"), 218, 1), nullptr)
      << "bw_iodll_code_adjust at line 218";
  // line 230: bw_iodll ddr3_master_dll (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_iodll"), 230, 1), nullptr)
      << "bw_iodll at line 230";
  // line 246: bw_u1_scanl_2x lockup_latch(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 246, 1), nullptr)
      << "bw_u1_scanl_2x at line 246";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
