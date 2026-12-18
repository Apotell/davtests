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
// Arguments: ff_dram_sc_bank1.v.hlc
// Source: tests/UtdSV/ff_dram_sc_bank1.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FfDramScBank1VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ff_dram_sc_bank1.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FfDramScBank1VTest, ReportsUnsupportedTypespec) {
  // line 126: dff_s #(39) ff_flop_bank0_row_0 (.q({dram_scbuf_data_r2_d1[127],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 126, 2), nullptr)
      << "dff_s at line 126";
  // line 207: dff_s #(39) ff_flop_bank0_row_1 (.q({dram_scbuf_data_r2_d1[126],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 207, 2), nullptr)
      << "dff_s at line 207";
  // line 288: dff_s #(39) ff_flop_bank0_row_2 (.q({dram_scbuf_data_r2_d1[125],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 288, 2), nullptr)
      << "dff_s at line 288";
  // line 369: dff_s #(39) ff_flop_bank0_row_3 (.q({dram_scbuf_data_r2_d1[124],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 369, 2), nullptr)
      << "dff_s at line 369";
  // line 450: dff_s #(32) ff_bank0_row_4 (.q({scbuf_dram_wr_data_r5_d1[63],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 450, 2), nullptr)
      << "dff_s at line 450";
  // line 517: dff_s #(34) ff_bank0_row_5 (.q({scbuf_dram_wr_data_r5_d1[62],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 517, 2), nullptr)
      << "dff_s at line 517";
  // line 589: dff_s #(41) ff_flop_bank0_col1_row012 (.q({sctag_dram_addr_d1[39:5],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 589, 1), nullptr)
      << "dff_s at line 589";
  // line 602: dff_s #(12) ff_flop_bank0_col1_row3 (.q({dram_sctag_rd_ack_d1,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 602, 1), nullptr)
      << "dff_s at line 602";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
