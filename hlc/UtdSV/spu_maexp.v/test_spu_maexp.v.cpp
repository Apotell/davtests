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
// Arguments: spu_maexp.v.hlc
// Source: tests/UtdSV/spu_maexp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SpuMaexpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "spu_maexp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpuMaexpVTest, ReportsUnsupportedTypespec) {
  // line 103: dffre_s #(1) spu_maexp_done_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 103, 1), nullptr)
      << "dffre_s at line 103";
  // line 132: dff_s #(1) idle_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 132, 1), nullptr)
      << "dff_s at line 132";
  // line 137: dffr_s #(1) rde_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 137, 1), nullptr)
      << "dffr_s at line 137";
  // line 142: dffr_s #(1) gotomulred1_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 142, 1), nullptr)
      << "dffr_s at line 142";
  // line 147: dffr_s #(1) echk_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 147, 1), nullptr)
      << "dffr_s at line 147";
  // line 152: dffr_s #(1) gotomulred2_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 152, 1), nullptr)
      << "dffr_s at line 152";
  // line 157: dffr_s #(1) esmax_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 157, 1), nullptr)
      << "dffr_s at line 157";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
