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
// Arguments: sctag_tagl_dp.v.hlc
// Source: tests/UtdSV/sctag_tagl_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagTaglDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_tagl_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagTaglDpVTest, ReportsUnsupportedTypespec) {
  // line 76: zzpar32 p0_way0 ( .z(parity_c2[0]), .d({4'b0,way0_tag_c2[`TAG_WIDTH-1:0]}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 76, 1), nullptr)
      << "zzpar32 at line 76";
  // line 78: dff_s #(`TAG_WIDTH) ff_tag_way0_c3 (.din(way0_tag_c2[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 78, 1), nullptr) << "dff_s at line 78";
  // line 81: zzpar32 p0_way1 ( .z(parity_c2[1]), .d({4'b0,way1_tag_c2[`TAG_WIDTH-1:0]}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 81, 1), nullptr)
      << "zzpar32 at line 81";
  // line 83: dff_s #(`TAG_WIDTH) ff_tag_way1_c3 (.din(way1_tag_c2[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 83, 1), nullptr) << "dff_s at line 83";
  // line 86: zzpar32 p0_way2 ( .z(parity_c2[2]), .d({4'b0,way2_tag_c2[`TAG_WIDTH-1:0]}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 86, 1), nullptr)
      << "zzpar32 at line 86";
  // line 88: dff_s #(`TAG_WIDTH) ff_tag_way2_c3 (.din(way2_tag_c2[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 88, 1), nullptr) << "dff_s at line 88";
  // line 92: mux3ds #(`TAG_WIDTH) mux_tag_triad0 (.dout (tag_triad0_c3[`TAG_WIDTH-1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 92, 1), nullptr)
      << "mux3ds at line 92";
  // line 100: mux3ds #(`TAG_WIDTH) mux_tag_triad1 (.dout (tag_triad1_c3[`TAG_WIDTH-1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 100, 1), nullptr)
      << "mux3ds at line 100";
  // line 109: zzpar32 p0_way3 ( .z(parity_c2[3]), .d({4'b0,way3_tag_c2[`TAG_WIDTH-1:0]}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 109, 1), nullptr)
      << "zzpar32 at line 109";
  // line 111: dff_s #(`TAG_WIDTH) ff_tag_way3_c3 (.din(way3_tag_c2[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 111, 1), nullptr)
      << "dff_s at line 111";
  // line 114: zzpar32 p0_way4 ( .z(parity_c2[4]), .d({4'b0,way4_tag_c2[`TAG_WIDTH-1:0]}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 114, 1), nullptr)
      << "zzpar32 at line 114";
  // line 116: dff_s #(`TAG_WIDTH) ff_tag_way4_c3 (.din(way4_tag_c2[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 116, 1), nullptr)
      << "dff_s at line 116";
  // line 119: zzpar32 p0_way5 ( .z(parity_c2[5]), .d({4'b0,way5_tag_c2[`TAG_WIDTH-1:0]}));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar32"), 119, 1), nullptr)
      << "zzpar32 at line 119";
  // line 121: dff_s #(`TAG_WIDTH) ff_tag_way5_c3 (.din(way5_tag_c2[`TAG_WIDTH-1:0]), .clk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 121, 1), nullptr)
      << "dff_s at line 121";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
