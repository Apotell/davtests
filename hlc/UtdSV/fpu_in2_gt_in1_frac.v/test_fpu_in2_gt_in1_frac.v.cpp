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
// Arguments: fpu_in2_gt_in1_frac.v.hlc
// Source: tests/UtdSV/fpu_in2_gt_in1_frac.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuIn2GtIn1FracVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_in2_gt_in1_frac.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuIn2GtIn1FracVTest, ReportsUnsupportedTypespec) {
  // line 110: fpu_in2_gt_in1_3b fpu_in2_gt_in1_54_52 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 110, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 110";
  // line 118: fpu_in2_gt_in1_2b fpu_in2_gt_in1_51_50 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_2b"), 118, 1), nullptr)
      << "fpu_in2_gt_in1_2b at line 118";
  // line 126: fpu_in2_gt_in1_2b fpu_in2_gt_in1_49_48 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_2b"), 126, 1), nullptr)
      << "fpu_in2_gt_in1_2b at line 126";
  // line 134: fpu_in2_gt_in1_3b fpu_in2_gt_in1_47_45 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 134, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 134";
  // line 142: fpu_in2_gt_in1_3b fpu_in2_gt_in1_44_42 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 142, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 142";
  // line 150: fpu_in2_gt_in1_3b fpu_in2_gt_in1_41_39 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 150, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 150";
  // line 158: fpu_in2_gt_in1_3b fpu_in2_gt_in1_38_36 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 158, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 158";
  // line 166: fpu_in2_gt_in1_3b fpu_in2_gt_in1_35_33 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 166, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 166";
  // line 174: fpu_in2_gt_in1_3b fpu_in2_gt_in1_32_30 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 174, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 174";
  // line 182: fpu_in2_gt_in1_3b fpu_in2_gt_in1_29_27 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 182, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 182";
  // line 190: fpu_in2_gt_in1_3b fpu_in2_gt_in1_26_24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 190, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 190";
  // line 198: fpu_in2_gt_in1_3b fpu_in2_gt_in1_23_21 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 198, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 198";
  // line 206: fpu_in2_gt_in1_3b fpu_in2_gt_in1_20_18 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 206, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 206";
  // line 214: fpu_in2_gt_in1_3b fpu_in2_gt_in1_17_15 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 214, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 214";
  // line 222: fpu_in2_gt_in1_3b fpu_in2_gt_in1_14_12 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 222, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 222";
  // line 230: fpu_in2_gt_in1_3b fpu_in2_gt_in1_11_9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 230, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 230";
  // line 238: fpu_in2_gt_in1_3b fpu_in2_gt_in1_8_6 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 238, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 238";
  // line 246: fpu_in2_gt_in1_3b fpu_in2_gt_in1_5_3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 246, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 246";
  // line 254: fpu_in2_gt_in1_3b fpu_in2_gt_in1_2_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3b"), 254, 1), nullptr)
      << "fpu_in2_gt_in1_3b at line 254";
  // line 263: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_51_45 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 263, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 263";
  // line 275: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_44_36 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 275, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 275";
  // line 287: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_35_27 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 287, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 287";
  // line 299: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_26_18 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 299, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 299";
  // line 311: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_17_9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 311, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 311";
  // line 323: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_8_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 323, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 323";
  // line 336: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_51_27 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 336, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 336";
  // line 348: fpu_in2_gt_in1_3to1 fpu_in2_gt_in1_26_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in2_gt_in1_3to1"), 348, 1), nullptr)
      << "fpu_in2_gt_in1_3to1 at line 348";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
