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
// Arguments: lsu_dcdp.v.hlc
// Source: tests/UtdSV/lsu_dcdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuDcdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_dcdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuDcdpVTest, ReportsUnsupportedTypespec) {
  // line 245: mux4ds #(8) align_byte0_1h_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 245, 1), nullptr)
      << "mux4ds at line 245";
  // line 270: mux4ds #(8) align_byte0_2h_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 270, 1), nullptr)
      << "mux4ds at line 270";
  // line 306: mux4ds #(8) align_byte1_1h_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 306, 1), nullptr)
      << "mux4ds at line 306";
  // line 331: mux4ds #(8) align_byte1_2h_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 331, 1), nullptr)
      << "mux4ds at line 331";
  // line 384: mux4ds #(8) align_byte2_1st_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 384, 1), nullptr)
      << "mux4ds at line 384";
  // line 430: mux4ds #(8) align_byte3_1st_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 430, 1), nullptr)
      << "mux4ds at line 430";
  // line 582: dff_s #(32) ld_data_msb_stgg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 582, 1), nullptr)
      << "dff_s at line 582";
  // line 592: dff_s #(5) dcache_alt_stgm (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 592, 1), nullptr)
      << "dff_s at line 592";
  // line 602: dff_s #(5) dcache_alt_stgg (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 602, 1), nullptr)
      << "dff_s at line 602";
  // line 630: dff_s #(3) ldst_size_stgg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 630, 1), nullptr)
      << "dff_s at line 630";
  // line 639: dff_s #(8) stgg_morphadd(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 639, 1), nullptr)
      << "dff_s at line 639";
  // line 898: dff_s #(37) stgg_mergesel(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 898, 1), nullptr)
      << "dff_s at line 898";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
