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
// Arguments: bw_r_l2d.v.hlc
// Source: tests/UtdSV/bw_r_l2d.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BwRL2dVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "bw_r_l2d.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BwRL2dVTest, ReportsUnsupportedTypespec) {
  // line 116: bw_r_l2d_rep_bot bot_rep (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_l2d_rep_bot"), 116, 4), nullptr)
      << "bw_r_l2d_rep_bot at line 116";
  // line 165: bw_r_l2d_rep_top top_rep (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_l2d_rep_top"), 165, 4), nullptr)
      << "bw_r_l2d_rep_top at line 165";
  // line 209: bw_r_l2d_32k mem_0(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_l2d_32k"), 209, 4), nullptr)
      << "bw_r_l2d_32k at line 209";
  // line 239: bw_r_l2d_32k mem_1(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_l2d_32k"), 239, 4), nullptr)
      << "bw_r_l2d_32k at line 239";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
