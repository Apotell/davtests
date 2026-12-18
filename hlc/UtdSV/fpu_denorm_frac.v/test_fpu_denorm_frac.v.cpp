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
// Arguments: fpu_denorm_frac.v.hlc
// Source: tests/UtdSV/fpu_denorm_frac.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuDenormFracVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_denorm_frac.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuDenormFracVTest, ReportsUnsupportedTypespec) {
  // line 105: fpu_denorm_3b i_fpu_denorm_53_51 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 105, 1), nullptr)
      << "fpu_denorm_3b at line 105";
  // line 113: fpu_denorm_3b i_fpu_denorm_50_48 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 113, 1), nullptr)
      << "fpu_denorm_3b at line 113";
  // line 121: fpu_denorm_3b i_fpu_denorm_47_45 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 121, 1), nullptr)
      << "fpu_denorm_3b at line 121";
  // line 129: fpu_denorm_3b i_fpu_denorm_44_42 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 129, 1), nullptr)
      << "fpu_denorm_3b at line 129";
  // line 137: fpu_denorm_3b i_fpu_denorm_41_39 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 137, 1), nullptr)
      << "fpu_denorm_3b at line 137";
  // line 145: fpu_denorm_3b i_fpu_denorm_38_36 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 145, 1), nullptr)
      << "fpu_denorm_3b at line 145";
  // line 153: fpu_denorm_3b i_fpu_denorm_35_33 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 153, 1), nullptr)
      << "fpu_denorm_3b at line 153";
  // line 161: fpu_denorm_3b i_fpu_denorm_32_30 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 161, 1), nullptr)
      << "fpu_denorm_3b at line 161";
  // line 169: fpu_denorm_3b i_fpu_denorm_29_27 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 169, 1), nullptr)
      << "fpu_denorm_3b at line 169";
  // line 177: fpu_denorm_3b i_fpu_denorm_26_24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 177, 1), nullptr)
      << "fpu_denorm_3b at line 177";
  // line 185: fpu_denorm_3b i_fpu_denorm_23_21 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 185, 1), nullptr)
      << "fpu_denorm_3b at line 185";
  // line 193: fpu_denorm_3b i_fpu_denorm_20_18 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 193, 1), nullptr)
      << "fpu_denorm_3b at line 193";
  // line 201: fpu_denorm_3b i_fpu_denorm_17_15 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 201, 1), nullptr)
      << "fpu_denorm_3b at line 201";
  // line 209: fpu_denorm_3b i_fpu_denorm_14_12 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 209, 1), nullptr)
      << "fpu_denorm_3b at line 209";
  // line 217: fpu_denorm_3b i_fpu_denorm_11_9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 217, 1), nullptr)
      << "fpu_denorm_3b at line 217";
  // line 225: fpu_denorm_3b i_fpu_denorm_8_6 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 225, 1), nullptr)
      << "fpu_denorm_3b at line 225";
  // line 233: fpu_denorm_3b i_fpu_denorm_5_3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 233, 1), nullptr)
      << "fpu_denorm_3b at line 233";
  // line 241: fpu_denorm_3b i_fpu_denorm_2_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3b"), 241, 1), nullptr)
      << "fpu_denorm_3b at line 241";
  // line 250: fpu_denorm_3to1 i_fpu_denorm_53_45 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 250, 1), nullptr)
      << "fpu_denorm_3to1 at line 250";
  // line 262: fpu_denorm_3to1 i_fpu_denorm_44_36 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 262, 1), nullptr)
      << "fpu_denorm_3to1 at line 262";
  // line 274: fpu_denorm_3to1 i_fpu_denorm_35_27 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 274, 1), nullptr)
      << "fpu_denorm_3to1 at line 274";
  // line 286: fpu_denorm_3to1 i_fpu_denorm_26_18 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 286, 1), nullptr)
      << "fpu_denorm_3to1 at line 286";
  // line 298: fpu_denorm_3to1 i_fpu_denorm_17_9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 298, 1), nullptr)
      << "fpu_denorm_3to1 at line 298";
  // line 310: fpu_denorm_3to1 i_fpu_denorm_8_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 310, 1), nullptr)
      << "fpu_denorm_3to1 at line 310";
  // line 323: fpu_denorm_3to1 i_fpu_denorm_53_27 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 323, 1), nullptr)
      << "fpu_denorm_3to1 at line 323";
  // line 335: fpu_denorm_3to1 i_fpu_denorm_26_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_denorm_3to1"), 335, 1), nullptr)
      << "fpu_denorm_3to1 at line 335";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
