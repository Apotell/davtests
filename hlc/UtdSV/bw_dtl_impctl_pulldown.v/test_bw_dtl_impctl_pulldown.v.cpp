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
  // Sampled: 35 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
