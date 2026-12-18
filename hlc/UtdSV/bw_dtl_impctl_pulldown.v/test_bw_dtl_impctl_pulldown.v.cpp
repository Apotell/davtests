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
// Arguments: bw_dtl_impctl_pulldown.v.hlc
// Source: tests/UtdSV/bw_dtl_impctl_pulldown.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BwDtlImpctlPulldownVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "bw_dtl_impctl_pulldown.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BwDtlImpctlPulldownVTest, ReportsUnsupportedTypespec) {
  // line 67: bw_u1_inv_5x I44_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 67, 1), nullptr)
      << "bw_u1_inv_5x at line 67";
  // line 70: bw_u1_inv_5x I43_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 70, 1), nullptr)
      << "bw_u1_inv_5x at line 70";
  // line 73: bw_u1_inv_4x I28_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 73, 1), nullptr)
      << "bw_u1_inv_4x at line 73";
  // line 76: bw_u1_inv_10x I29_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 76, 1), nullptr)
      << "bw_u1_inv_10x at line 76";
  // line 79: bw_u1_inv_5x I44_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 79, 1), nullptr)
      << "bw_u1_inv_5x at line 79";
  // line 82: bw_u1_inv_5x I43_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 82, 1), nullptr)
      << "bw_u1_inv_5x at line 82";
  // line 85: bw_u1_inv_10x I29_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 85, 1), nullptr)
      << "bw_u1_inv_10x at line 85";
  // line 88: bw_u1_inv_4x I28_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 88, 1), nullptr)
      << "bw_u1_inv_4x at line 88";
  // line 91: bw_io_impctl_dtl_dnrcn I241 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_impctl_dtl_dnrcn"), 91, 1), nullptr)
      << "bw_io_impctl_dtl_dnrcn at line 91";
  // line 102: bw_u1_inv_5x I44_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 102, 1), nullptr)
      << "bw_u1_inv_5x at line 102";
  // line 105: bw_u1_inv_5x I43_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 105, 1), nullptr)
      << "bw_u1_inv_5x at line 105";
  // line 108: bw_u1_inv_10x I29_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 108, 1), nullptr)
      << "bw_u1_inv_10x at line 108";
  // line 111: bw_u1_inv_4x I28_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 111, 1), nullptr)
      << "bw_u1_inv_4x at line 111";
  // line 114: bw_u1_inv_5x I44_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 114, 1), nullptr)
      << "bw_u1_inv_5x at line 114";
  // line 117: bw_u1_inv_5x I43_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 117, 1), nullptr)
      << "bw_u1_inv_5x at line 117";
  // line 120: bw_u1_inv_10x I29_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 120, 1), nullptr)
      << "bw_u1_inv_10x at line 120";
  // line 123: bw_u1_inv_4x I28_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 123, 1), nullptr)
      << "bw_u1_inv_4x at line 123";
  // line 126: bw_u1_inv_5x I44_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 126, 1), nullptr)
      << "bw_u1_inv_5x at line 126";
  // line 129: bw_u1_inv_5x I43_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 129, 1), nullptr)
      << "bw_u1_inv_5x at line 129";
  // line 132: bw_u1_inv_10x I29_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 132, 1), nullptr)
      << "bw_u1_inv_10x at line 132";
  // line 135: bw_u1_inv_4x I28_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 135, 1), nullptr)
      << "bw_u1_inv_4x at line 135";
  // line 138: bw_io_impctl_smachine_new I23 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_impctl_smachine_new"), 138, 1), nullptr)
      << "bw_io_impctl_smachine_new at line 138";
  // line 165: bw_io_impctl_dtl_clkgen I24 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_impctl_dtl_clkgen"), 165, 1), nullptr)
      << "bw_io_impctl_dtl_clkgen at line 165";
  // line 178: bw_u1_inv_5x I44_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 178, 1), nullptr)
      << "bw_u1_inv_5x at line 178";
  // line 181: bw_u1_inv_5x I43_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 181, 1), nullptr)
      << "bw_u1_inv_5x at line 181";
  // line 184: bw_u1_inv_10x I29_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 184, 1), nullptr)
      << "bw_u1_inv_10x at line 184";
  // line 187: bw_u1_inv_4x I28_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 187, 1), nullptr)
      << "bw_u1_inv_4x at line 187";
  // line 190: bw_u1_ckenbuf_14x I30 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_ckenbuf_14x"), 190, 1), nullptr)
      << "bw_u1_ckenbuf_14x at line 190";
  // line 195: bw_u1_inv_10x I33 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 195, 1), nullptr)
      << "bw_u1_inv_10x at line 195";
  // line 198: bw_u1_inv_5x I43_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 198, 1), nullptr)
      << "bw_u1_inv_5x at line 198";
  // line 201: bw_u1_inv_5x I44_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 201, 1), nullptr)
      << "bw_u1_inv_5x at line 201";
  // line 204: bw_u1_inv_10x I29_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 204, 1), nullptr)
      << "bw_u1_inv_10x at line 204";
  // line 207: bw_u1_inv_4x I28_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 207, 1), nullptr)
      << "bw_u1_inv_4x at line 207";
  // line 210: bw_u1_inv_8x I40 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_8x"), 210, 1), nullptr)
      << "bw_u1_inv_8x at line 210";
  // line 213: bw_u1_inv_8x I41 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_8x"), 213, 1), nullptr)
      << "bw_u1_inv_8x at line 213";
  // line 216: bw_u1_inv_4x I42 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 216, 1), nullptr)
      << "bw_u1_inv_4x at line 216";
  // line 219: bw_u1_inv_5x I43_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 219, 1), nullptr)
      << "bw_u1_inv_5x at line 219";
  // line 222: bw_u1_inv_5x I44_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_5x"), 222, 1), nullptr)
      << "bw_u1_inv_5x at line 222";
  // line 225: bw_u1_inv_4x I28_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_4x"), 225, 1), nullptr)
      << "bw_u1_inv_4x at line 225";
  // line 228: bw_u1_inv_10x I29_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_10x"), 228, 1), nullptr)
      << "bw_u1_inv_10x at line 228";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
