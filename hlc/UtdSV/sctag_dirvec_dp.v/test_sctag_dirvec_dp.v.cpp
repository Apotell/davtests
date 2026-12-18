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
// Arguments: sctag_dirvec_dp.v.hlc
// Source: tests/UtdSV/sctag_dirvec_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagDirvecDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_dirvec_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagDirvecDpVTest, ReportsUnsupportedTypespec) {
  // line 72: dff_s #(112) ff_dirdp_inval_pckt_c7 (.din(dirdp_inval_pckt_c6[111:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 72, 1), nullptr) << "dff_s at line 72";
  // line 84: dff_s #(3) ff_dirvecdp_way_info_c7 (.din(dirvecdp_way_info_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 84, 1), nullptr) << "dff_s at line 84";
  // line 101: dff_s #(128) ff_dc_cam_hit_c6 ( .din(dc_cam_hit_c5[127:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 101, 1), nullptr)
      << "dff_s at line 101";
  // line 109: mux2ds #(32) mux1_cam_hit_c5 ( .dout(ic_cam_hit_c5[31:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 109, 1), nullptr)
      << "mux2ds at line 109";
  // line 115: mux2ds #(32) mux2_cam_hit_c5 ( .dout(ic_cam_hit_c5[63:32]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 115, 1), nullptr)
      << "mux2ds at line 115";
  // line 121: dff_s #(32) ff_dc1_cam_hit_c6 ( .din(ic_cam_hit_c5[31:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 121, 1), nullptr)
      << "dff_s at line 121";
  // line 128: dff_s #(32) ff_dc2_cam_hit_c6 ( .din(ic_cam_hit_c5[63:32]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 128, 1), nullptr)
      << "dff_s at line 128";
  // line 285: mux2ds #(2) mux2_c_vec0_way ( .dout(enc_c_vec0_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 285, 3), nullptr)
      << "mux2ds at line 285";
  // line 319: mux2ds #(2) mux2_c_vec4_way ( .dout(enc_c_vec4_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 319, 3), nullptr)
      << "mux2ds at line 319";
  // line 353: mux2ds #(2) mux2_c_vec8_way ( .dout(enc_c_vec8_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 353, 3), nullptr)
      << "mux2ds at line 353";
  // line 387: mux2ds #(2) mux2_c_vec12_way ( .dout(enc_c_vec12_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 387, 3), nullptr)
      << "mux2ds at line 387";
  // line 421: mux2ds #(2) mux2_c_vec16_way ( .dout(enc_c_vec16_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 421, 3), nullptr)
      << "mux2ds at line 421";
  // line 455: mux2ds #(2) mux2_c_vec20_way ( .dout(enc_c_vec20_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 455, 3), nullptr)
      << "mux2ds at line 455";
  // line 489: mux2ds #(2) mux2_c_vec24_way ( .dout(enc_c_vec24_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 489, 3), nullptr)
      << "mux2ds at line 489";
  // line 523: mux2ds #(2) mux2_c_vec28_way ( .dout(enc_c_vec28_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 523, 3), nullptr)
      << "mux2ds at line 523";
  // line 542: mux4ds #(3) mux1_way_way_wayvld00_c6 ( .dout(way_wayvld00_mux1_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 542, 3), nullptr)
      << "mux4ds at line 542";
  // line 552: mux4ds #(3) mux2_way_way_wayvld00_c6 ( .dout(way_wayvld00_mux2_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 552, 3), nullptr)
      << "mux4ds at line 552";
  // line 562: mux2ds #(3) mux3_way_way_wayvld00_c6 ( .dout(way_wayvld00_mux3_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 562, 3), nullptr)
      << "mux2ds at line 562";
  // line 823: mux4ds #(3) mux1_way_way_wayvld01_c6 ( .dout(way_wayvld01_mux1_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 823, 17), nullptr)
      << "mux4ds at line 823";
  // line 833: mux4ds #(3) mux2_way_way_wayvld01_c6 ( .dout(way_wayvld01_mux2_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 833, 17), nullptr)
      << "mux4ds at line 833";
  // line 843: mux2ds #(3) mux3_way_way_wayvld01_c6 ( .dout(way_wayvld01_mux3_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 843, 17), nullptr)
      << "mux2ds at line 843";
  // line 975: mux2ds #(2) mux2_c_vec64_way ( .dout(enc_c_vec64_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 975, 17), nullptr)
      << "mux2ds at line 975";
  // line 1007: mux2ds #(2) mux2_c_vec68_way ( .dout(enc_c_vec68_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1007, 17), nullptr)
      << "mux2ds at line 1007";
  // line 1039: mux2ds #(2) mux2_c_vec72_way ( .dout(enc_c_vec72_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1039, 17), nullptr)
      << "mux2ds at line 1039";
  // line 1071: mux2ds #(2) mux2_c_vec76_way ( .dout(enc_c_vec76_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1071, 17), nullptr)
      << "mux2ds at line 1071";
  // line 1103: mux2ds #(2) mux2_c_vec80_way ( .dout(enc_c_vec80_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1103, 17), nullptr)
      << "mux2ds at line 1103";
  // line 1135: mux2ds #(2) mux2_c_vec84_way ( .dout(enc_c_vec84_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1135, 17), nullptr)
      << "mux2ds at line 1135";
  // line 1167: mux2ds #(2) mux2_c_vec88_way ( .dout(enc_c_vec88_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1167, 17), nullptr)
      << "mux2ds at line 1167";
  // line 1199: mux2ds #(2) mux2_c_vec92_way ( .dout(enc_c_vec92_way_c6[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1199, 17), nullptr)
      << "mux2ds at line 1199";
  // line 1215: mux4ds #(3) mux1_way_way_wayvld10_c6 ( .dout(way_wayvld10_mux1_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1215, 17), nullptr)
      << "mux4ds at line 1215";
  // line 1225: mux4ds #(3) mux2_way_way_wayvld10_c6 ( .dout(way_wayvld10_mux2_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1225, 17), nullptr)
      << "mux4ds at line 1225";
  // line 1235: mux2ds #(3) mux3_way_way_wayvld10_c6 ( .dout(way_wayvld10_mux3_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1235, 17), nullptr)
      << "mux2ds at line 1235";
  // line 1495: mux4ds #(3) mux1_way_way_wayvld11_c6 ( .dout(way_wayvld11_mux1_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1495, 17), nullptr)
      << "mux4ds at line 1495";
  // line 1505: mux4ds #(3) mux2_way_way_wayvld11_c6 ( .dout(way_wayvld11_mux2_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1505, 17), nullptr)
      << "mux4ds at line 1505";
  // line 1515: mux2ds #(3) mux3_way_way_wayvld11_c6 ( .dout(way_wayvld11_mux3_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 1515, 17), nullptr)
      << "mux2ds at line 1515";
  // line 1592: mux4ds #(3) mux_way_waywayvld_c6 ( .dout(dirvecdp_way_info_c6[2:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 1592, 16), nullptr)
      << "mux4ds at line 1592";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
