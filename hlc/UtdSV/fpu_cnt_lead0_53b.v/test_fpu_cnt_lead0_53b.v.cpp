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
// Arguments: fpu_cnt_lead0_53b.v.hlc
// Source: tests/UtdSV/fpu_cnt_lead0_53b.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuCntLead053bVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_cnt_lead0_53b.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuCntLead053bVTest, ReportsUnsupportedTypespec) {
  // line 136: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_52_49 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 136, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 136";
  // line 144: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_48_45 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 144, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 144";
  // line 152: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_44_41 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 152, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 152";
  // line 160: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_40_37 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 160, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 160";
  // line 168: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_36_33 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 168, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 168";
  // line 176: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_32_29 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 176, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 176";
  // line 184: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_28_25 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 184, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 184";
  // line 192: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_24_21 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 192, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 192";
  // line 200: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_20_17 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 200, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 200";
  // line 208: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_16_13 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 208, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 208";
  // line 216: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_12_9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 216, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 216";
  // line 224: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_8_5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 224, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 224";
  // line 232: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_4_1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 232, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 232";
  // line 243: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_52_45 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 243, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 243";
  // line 256: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_44_37 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 256, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 256";
  // line 269: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_36_29 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 269, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 269";
  // line 282: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_28_21 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 282, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 282";
  // line 295: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_20_13 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 295, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 295";
  // line 308: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_12_5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 308, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 308";
  // line 327: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_52_37 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 327, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 327";
  // line 343: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_36_21 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 343, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 343";
  // line 359: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_20_5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 359, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 359";
  // line 378: fpu_cnt_lead0_lvl4 i_fpu_cnt_lead0_lvl4_52_21 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl4"), 378, 1), nullptr)
      << "fpu_cnt_lead0_lvl4 at line 378";
  // line 397: fpu_cnt_lead0_lvl4 i_fpu_cnt_lead0_lvl4_20_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl4"), 397, 1), nullptr)
      << "fpu_cnt_lead0_lvl4 at line 397";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
