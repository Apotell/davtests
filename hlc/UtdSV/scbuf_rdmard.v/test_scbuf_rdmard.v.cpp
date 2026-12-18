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
// Arguments: scbuf_rdmard.v.hlc
// Source: tests/UtdSV/scbuf_rdmard.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ScbufRdmardVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "scbuf_rdmard.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ScbufRdmardVTest, ReportsUnsupportedTypespec) {
  // line 97: clken_buf clk_buf_ctag (.clk(en_clk_ctag), .rclk(rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 97, 1), nullptr)
      << "clken_buf at line 97";
  // line 101: dff_s #(15) ff_sctag_scbuf_ctag_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 101, 1), nullptr)
      << "dff_s at line 101";
  // line 107: dff_s #(15) ff_sctag_scbuf_ctag_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 107, 1), nullptr)
      << "dff_s at line 107";
  // line 118: clken_buf clk_buf_data (.clk (en_clk_data), .rclk (rclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 118, 1), nullptr)
      << "clken_buf at line 118";
  // line 121: dff_s #(1) ff_sctag_scbuf_req_en_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 121, 1), nullptr)
      << "dff_s at line 121";
  // line 126: dff_s #(1) ff_sctag_scbuf_req_en_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 126, 1), nullptr)
      << "dff_s at line 126";
  // line 131: dff_s #(1) ff_sctag_scbuf_req_en_c10
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 131, 1), nullptr)
      << "dff_s at line 131";
  // line 138: dff_s #(1) ff_sctag_scbuf_word_vld_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 138, 1), nullptr)
      << "dff_s at line 138";
  // line 143: dff_s #(1) ff_sctag_scbuf_word_vld_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 143, 1), nullptr)
      << "dff_s at line 143";
  // line 148: dff_s #(1) ff_sctag_scbuf_word_vld_c10
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 148, 1), nullptr)
      << "dff_s at line 148";
  // line 157: dff_s #(624) ff_scdata_scbuf_decc_out_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 157, 1), nullptr)
      << "dff_s at line 157";
  // line 165: dff_s #(4) ff_sctag_scbuf_word_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 165, 1), nullptr)
      << "dff_s at line 165";
  // line 170: dff_s #(4) ff_sctag_scbuf_word_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 170, 1), nullptr)
      << "dff_s at line 170";
  // line 194: mux4ds #(78) mux_scdata_scbuf_decc_out_r
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 194, 1), nullptr)
      << "mux4ds at line 194";
  // line 201: mux4ds #(78) mux_scdata_scbuf_decc_out_l
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 201, 1), nullptr)
      << "mux4ds at line 201";
  // line 210: mux4ds #(39) mux_scdata_scbuf_decc_out
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 210, 1), nullptr)
      << "mux4ds at line 210";
  // line 218: dff_s #(39) ff_scdata_scbuf_decc_out_c10
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 218, 1), nullptr)
      << "dff_s at line 218";
  // line 228: zzecc_sctag_ecc39 u_ecctree_39b
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 228, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 228";
  // line 242: mux2ds #(32) mux_data_ctag_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 242, 1), nullptr)
      << "mux2ds at line 242";
  // line 247: dff_s #(32) ff_data_ctag_mux_out_c10
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 247, 1), nullptr)
      << "dff_s at line 247";
  // line 253: dff_s #(1) ff_rdmard_uncorr_err_c11
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 253, 1), nullptr)
      << "dff_s at line 253";
  // line 259: dff_s #(1) ff_rdmard_corr_err_c11
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
