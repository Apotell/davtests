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
// Arguments: synchronizer_asr_dup.v.hlc
// Source: tests/UtdSV/synchronizer_asr_dup.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SynchronizerAsrDupVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "synchronizer_asr_dup.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SynchronizerAsrDupVTest, ReportsUnsupportedTypespec) {
  // line 42: bw_u1_soff_8x repeater (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soff_8x"), 42, 4), nullptr)
      << "bw_u1_soff_8x at line 42";
  // line 50: bw_u1_scanl_2x lockup (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 50, 4), nullptr)
      << "bw_u1_scanl_2x at line 50";
  // line 56: bw_u1_soffasr_2x syncff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 56, 4), nullptr)
      << "bw_u1_soffasr_2x at line 56";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
