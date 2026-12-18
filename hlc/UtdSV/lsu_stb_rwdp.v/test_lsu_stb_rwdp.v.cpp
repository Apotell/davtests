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
// Arguments: lsu_stb_rwdp.v.hlc
// Source: tests/UtdSV/lsu_stb_rwdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuStbRwdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_stb_rwdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuStbRwdpVTest, ReportsUnsupportedTypespec) {
  // line 119: mux4ds #(64) stb_st_data_early_e_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 119, 1), nullptr)
      << "mux4ds at line 119";
  // line 132: dff_s #(64) stgm_rs2 ( //@@ bw_u1_soffi_2x
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 132, 1), nullptr)
      << "dff_s at line 132";
  // line 146: dff_s #(64) stgg_rs2 ( //@@ bw_u1_soffi_2x
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 146, 1), nullptr)
      << "dff_s at line 146";
  // line 153: dff_s #(8) stgm_sel ( //@@ bw_u1_soff_8x
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 153, 1), nullptr)
      << "dff_s at line 153";
  // line 190: mux4ds #(8) swap_byte0_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 190, 1), nullptr)
      << "mux4ds at line 190";
  // line 204: mux4ds #(8) swap_byte1_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 204, 1), nullptr)
      << "mux4ds at line 204";
  // line 217: mux3ds #(8) swap_byte2_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 217, 1), nullptr)
      << "mux3ds at line 217";
  // line 229: mux3ds #(8) swap_byte3_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 229, 1), nullptr)
      << "mux3ds at line 229";
  // line 241: mux3ds #(8) swap_byte4_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 241, 1), nullptr)
      << "mux3ds at line 241";
  // line 253: mux3ds #(8) swap_byte5_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 253, 1), nullptr)
      << "mux3ds at line 253";
  // line 265: mux3ds #(8) swap_byte6_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 265, 1), nullptr)
      << "mux3ds at line 265";
  // line 277: mux3ds #(8) swap_byte7_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 277, 1), nullptr)
      << "mux3ds at line 277";
  // line 308: mux3ds #(8) rpl_byte3_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 308, 1), nullptr)
      << "mux3ds at line 308";
  // line 330: mux3ds #(8) rpl_byte5_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 330, 1), nullptr)
      << "mux3ds at line 330";
  // line 348: mux3ds #(8) rpl_byte6_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux3ds"), 348, 1), nullptr)
      << "mux3ds at line 348";
  // line 365: mux4ds #(8) rpl_byte7_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 365, 1), nullptr)
      << "mux4ds at line 365";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
