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
// Arguments: bw_dtl_impctl_pullup.v.hlc
// Source: tests/UtdSV/bw_dtl_impctl_pullup.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BwDtlImpctlPullupVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "bw_dtl_impctl_pullup.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BwDtlImpctlPullupVTest, ReportsUnsupportedTypespec) {
  // line 65: bw_u1_inv_5x I44_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 65, 1), nullptr)
      << "bw_u1_inv_5x at line 65";
  // line 68: bw_u1_inv_5x I43_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 68, 1), nullptr)
      << "bw_u1_inv_5x at line 68";
  // line 71: bw_u1_inv_4x I28_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 71, 1), nullptr)
      << "bw_u1_inv_4x at line 71";
  // line 74: bw_u1_inv_10x I29_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 74, 1), nullptr)
      << "bw_u1_inv_10x at line 74";
  // line 77: bw_u1_inv_5x I44_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 77, 1), nullptr)
      << "bw_u1_inv_5x at line 77";
  // line 80: bw_u1_inv_5x I43_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 80, 1), nullptr)
      << "bw_u1_inv_5x at line 80";
  // line 83: bw_u1_inv_4x I28_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 83, 1), nullptr)
      << "bw_u1_inv_4x at line 83";
  // line 86: bw_u1_inv_10x I29_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 86, 1), nullptr)
      << "bw_u1_inv_10x at line 86";
  // line 89: bw_io_impctl_dtl_uprcn I241 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_impctl_dtl_uprcn"), 89, 1), nullptr)
      << "bw_io_impctl_dtl_uprcn at line 89";
  // line 101: bw_u1_inv_5x I44_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 101, 1), nullptr)
      << "bw_u1_inv_5x at line 101";
  // line 104: bw_u1_inv_5x I43_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 104, 1), nullptr)
      << "bw_u1_inv_5x at line 104";
  // line 107: bw_u1_inv_4x I28_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 107, 1), nullptr)
      << "bw_u1_inv_4x at line 107";
  // line 110: bw_u1_inv_10x I29_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 110, 1), nullptr)
      << "bw_u1_inv_10x at line 110";
  // line 113: bw_u1_inv_5x I44_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 113, 1), nullptr)
      << "bw_u1_inv_5x at line 113";
  // line 116: bw_u1_inv_5x I43_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 116, 1), nullptr)
      << "bw_u1_inv_5x at line 116";
  // line 119: bw_u1_inv_4x I28_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 119, 1), nullptr)
      << "bw_u1_inv_4x at line 119";
  // line 122: bw_u1_inv_10x I29_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 122, 1), nullptr)
      << "bw_u1_inv_10x at line 122";
  // line 125: bw_u1_inv_5x I44_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 125, 1), nullptr)
      << "bw_u1_inv_5x at line 125";
  // line 128: bw_u1_inv_5x I43_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 128, 1), nullptr)
      << "bw_u1_inv_5x at line 128";
  // line 131: bw_u1_inv_4x I28_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 131, 1), nullptr)
      << "bw_u1_inv_4x at line 131";
  // line 134: bw_u1_inv_10x I29_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 134, 1), nullptr)
      << "bw_u1_inv_10x at line 134";
  // line 137: bw_io_impctl_smachine_new I23 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_impctl_smachine_new"), 137, 1), nullptr)
      << "bw_io_impctl_smachine_new at line 137";
  // line 163: bw_io_impctl_dtl_clkgen I24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_impctl_dtl_clkgen"), 163, 1), nullptr)
      << "bw_io_impctl_dtl_clkgen at line 163";
  // line 176: bw_u1_inv_5x I44_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 176, 1), nullptr)
      << "bw_u1_inv_5x at line 176";
  // line 179: bw_u1_inv_5x I43_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 179, 1), nullptr)
      << "bw_u1_inv_5x at line 179";
  // line 182: bw_u1_inv_4x I28_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 182, 1), nullptr)
      << "bw_u1_inv_4x at line 182";
  // line 185: bw_u1_inv_10x I29_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 185, 1), nullptr)
      << "bw_u1_inv_10x at line 185";
  // line 188: bw_u1_ckenbuf_14x I30 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_ckenbuf_14x"), 188, 1), nullptr)
      << "bw_u1_ckenbuf_14x at line 188";
  // line 193: bw_u1_inv_10x I34 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 193, 1), nullptr)
      << "bw_u1_inv_10x at line 193";
  // line 196: bw_u1_inv_5x I43_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 196, 1), nullptr)
      << "bw_u1_inv_5x at line 196";
  // line 199: bw_u1_inv_5x I44_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 199, 1), nullptr)
      << "bw_u1_inv_5x at line 199";
  // line 202: bw_u1_inv_4x I28_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 202, 1), nullptr)
      << "bw_u1_inv_4x at line 202";
  // line 205: bw_u1_inv_10x I29_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 205, 1), nullptr)
      << "bw_u1_inv_10x at line 205";
  // line 208: bw_u1_inv_8x I41 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_8x"), 208, 1), nullptr)
      << "bw_u1_inv_8x at line 208";
  // line 211: bw_u1_inv_4x I42 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 211, 1), nullptr)
      << "bw_u1_inv_4x at line 211";
  // line 214: bw_u1_inv_5x I43_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 214, 1), nullptr)
      << "bw_u1_inv_5x at line 214";
  // line 217: bw_u1_inv_5x I44_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 217, 1), nullptr)
      << "bw_u1_inv_5x at line 217";
  // line 220: bw_u1_inv_4x I28_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 220, 1), nullptr)
      << "bw_u1_inv_4x at line 220";
  // line 223: bw_u1_inv_10x I29_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 223, 1), nullptr)
      << "bw_u1_inv_10x at line 223";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
