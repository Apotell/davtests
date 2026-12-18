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
// Arguments: fpu_cnt_lead0_64b.v.hlc
// Source: tests/UtdSV/fpu_cnt_lead0_64b.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuCntLead064bVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_cnt_lead0_64b.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuCntLead064bVTest, ReportsUnsupportedTypespec) {
  // line 152: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_63_60 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 152, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 152";
  // line 160: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_59_56 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 160, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 160";
  // line 168: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_55_52 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 168, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 168";
  // line 176: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_51_48 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 176, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 176";
  // line 184: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_47_44 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 184, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 184";
  // line 192: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_43_40 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 192, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 192";
  // line 200: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_39_36 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 200, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 200";
  // line 208: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_35_32 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 208, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 208";
  // line 216: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_31_28 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 216, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 216";
  // line 224: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_27_24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 224, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 224";
  // line 232: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_23_20 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 232, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 232";
  // line 240: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_19_16 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 240, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 240";
  // line 248: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_15_12 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 248, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 248";
  // line 256: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_11_8 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 256, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 256";
  // line 264: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_7_4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 264, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 264";
  // line 272: fpu_cnt_lead0_lvl1 i_fpu_cnt_lead0_lvl1_3_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl1"), 272, 1), nullptr)
      << "fpu_cnt_lead0_lvl1 at line 272";
  // line 281: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_63_56 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 281, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 281";
  // line 294: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_55_48 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 294, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 294";
  // line 307: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_47_40 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 307, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 307";
  // line 320: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_39_32 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 320, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 320";
  // line 333: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_31_24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 333, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 333";
  // line 346: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_23_16 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 346, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 346";
  // line 359: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_15_8 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 359, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 359";
  // line 372: fpu_cnt_lead0_lvl2 i_fpu_cnt_lead0_lvl2_7_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl2"), 372, 1), nullptr)
      << "fpu_cnt_lead0_lvl2 at line 372";
  // line 386: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_63_48 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 386, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 386";
  // line 402: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_47_32 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 402, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 402";
  // line 418: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_31_16 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 418, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 418";
  // line 434: fpu_cnt_lead0_lvl3 i_fpu_cnt_lead0_lvl3_15_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl3"), 434, 1), nullptr)
      << "fpu_cnt_lead0_lvl3 at line 434";
  // line 451: fpu_cnt_lead0_lvl4 i_fpu_cnt_lead0_lvl4_63_32 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl4"), 451, 1), nullptr)
      << "fpu_cnt_lead0_lvl4 at line 451";
  // line 470: fpu_cnt_lead0_lvl4 i_fpu_cnt_lead0_lvl4_31_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_cnt_lead0_lvl4"), 470, 1), nullptr)
      << "fpu_cnt_lead0_lvl4 at line 470";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
