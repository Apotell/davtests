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
// Arguments: scdata_ctr_io.v.hlc
// Source: tests/UtdSV/scdata_ctr_io.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ScdataCtrIoVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "scdata_ctr_io.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ScdataCtrIoVTest, ReportsUnsupportedTypespec) {
  // line 92: dff_s #(12) ff_cache_way_sel_c3 (.q(cache_way_sel_c3[11:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 92, 4), nullptr) << "dff_s at line 92";
  // line 102: dff_s #(10) ff_cache_set_c3 (.q(cache_set_c3[9:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 102, 4), nullptr)
      << "dff_s at line 102";
  // line 112: dff_s #(4) ff_cache_col_offset_c3 (.q(cache_col_offset_c3[3:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 112, 4), nullptr)
      << "dff_s at line 112";
  // line 116: dff_s #(4) ff_cache_col_offset_c4 (.q(cache_col_offset_c4[3:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 116, 4), nullptr)
      << "dff_s at line 116";
  // line 119: dff_s #(4) ff_cache_col_offset_c5 (.q(cache_col_offset_c5[3:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 119, 4), nullptr)
      << "dff_s at line 119";
  // line 126: dff_s #(16) ff_cache_word_en_c3 (.q(cache_word_en_c3[15:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 126, 4), nullptr)
      << "dff_s at line 126";
  // line 131: dff_s #(1) ff_cache_wr_en_c3 (.q(cache_wr_en_c3),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 131, 4), nullptr)
      << "dff_s at line 131";
  // line 141: dff_s #(1) ff_cache_sel_fbdecc_c4 (.q(cache_sel_fbdecc_c4),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 141, 4), nullptr)
      << "dff_s at line 141";
  // line 144: dff_s #(1) ff_cache_sel_fbdecc_c5 (.q(cache_sel_fbdecc_c5),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 144, 4), nullptr)
      << "dff_s at line 144";
  // line 149: dff_s #(1) ff_cache_fb_hit_c4 (.q(cache_fb_hit_c4),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 149, 4), nullptr)
      << "dff_s at line 149";
  // line 152: dff_s #(1) ff_cache_fb_hit_c5 (.q(cache_fb_hit_c5),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 152, 4), nullptr)
      << "dff_s at line 152";
  // line 157: dff_s #(78) ff_st_decc_out_c3 (.q(st_decc_out_c3[77:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 157, 4), nullptr)
      << "dff_s at line 157";
  // line 162: mux2ds #(624) mux_cache_decc_in_c3 (.dout(cache_decc_in_c3[623:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 162, 4), nullptr)
      << "mux2ds at line 162";
  // line 168: dff_s #(156) ff_scdata_sctag_decc_c6 (.q(scdata_sctag_decc_c6_ctr[155:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 168, 4), nullptr)
      << "dff_s at line 168";
  // line 175: mux2ds #(624) mux_rd_decc_out_c5 (.dout(rd_decc_out_c5[623:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 175, 4), nullptr)
      << "mux2ds at line 175";
  // line 183: dff_s #(624) ff_scdata_decc_out_c6 (.q(scdata_decc_out_c6[623:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 183, 4), nullptr)
      << "dff_s at line 183";
  // line 196: mux2ds #(156) mux_decc_c5_01 (.dout(decc_c5_01[155:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 196, 4), nullptr)
      << "mux2ds at line 196";
  // line 202: mux2ds #(156) mux_decc_c5_23 (.dout(decc_c5_23[155:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 202, 4), nullptr)
      << "mux2ds at line 202";
  // line 208: mux2ds #(156) mux_scdata_sctag_decc_c5 (.dout(scdata_sctag_decc_c5[155:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 208, 4), nullptr)
      << "mux2ds at line 208";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
