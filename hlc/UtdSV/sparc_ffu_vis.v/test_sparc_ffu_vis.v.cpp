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
// Arguments: sparc_ffu_vis.v.hlc
// Source: tests/UtdSV/sparc_ffu_vis.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcFfuVisVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_ffu_vis.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcFfuVisVTest, ReportsUnsupportedTypespec) {
  // line 93: sparc_ffu_part_add32 part_adder_hi(.z(add_out[63:32]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sparc_ffu_part_add32"), 93, 4), nullptr)
      << "sparc_ffu_part_add32 at line 93";
  // line 98: sparc_ffu_part_add32 part_adder_lo(.z(add_out[31:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sparc_ffu_part_add32"), 98, 4), nullptr)
      << "sparc_ffu_part_add32 at line 98";
  // line 111: dp_buffer #(64) align_rs1_buf(.dout(align_rs1[63:0]), .in(dp_vis_rs1_data[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 111, 4), nullptr)
      << "dp_buffer at line 111";
  // line 112: dp_buffer #(56) align_rs2_buf(.dout(align_rs2[63:8]), .in(dp_vis_rs2_data[63:8]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 112, 4), nullptr)
      << "dp_buffer at line 112";
  // line 113: mux4ds #(72) falign_mux1(.dout(align_data1[71:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 113, 4), nullptr)
      << "mux4ds at line 113";
  // line 122: dp_mux2es #(64) falign_mux2(.dout(align_out[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_mux2es"), 122, 4), nullptr)
      << "dp_mux2es at line 122";
  // line 145: mux3ds #(64) pass_mux(.dout(logic_pass[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 145, 4), nullptr)
      << "mux3ds at line 145";
  // line 154: mux4ds #(64) logic_mux(.dout(log_out[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 154, 4), nullptr)
      << "mux4ds at line 154";
  // line 169: mux3ds #(64) output_mux(.dout(vis_dp_rd_data[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 169, 4), nullptr)
      << "mux3ds at line 169";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
