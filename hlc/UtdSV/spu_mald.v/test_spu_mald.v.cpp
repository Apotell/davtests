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
// Arguments: spu_mald.v.hlc
// Source: tests/UtdSV/spu_mald.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SpuMaldVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "spu_mald.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpuMaldVTest, ReportsUnsupportedTypespec) {
  // line 112: dffre_s #(1) spu_mald_done_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 112, 1), nullptr)
      << "dffre_s at line 112";
  // line 128: dff_s #(1) idle_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 128, 1), nullptr)
      << "dff_s at line 128";
  // line 133: dffr_s #(1) ldreq_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 133, 1), nullptr)
      << "dffr_s at line 133";
  // line 138: dffr_s #(1) wait4ln_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 138, 1), nullptr)
      << "dffr_s at line 138";
  // line 143: dffr_s #(1) mamemwr_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 143, 1), nullptr)
      << "dffr_s at line 143";
  // line 148: dffr_s #(1) chk4mpa1maddr0_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 148, 1), nullptr)
      << "dffr_s at line 148";
  // line 201: dffr_s #(1) wen_dly_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 201, 1), nullptr)
      << "dffr_s at line 201";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
