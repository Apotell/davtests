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
// Arguments: sync_pulse_synchronizer.v.hlc
// Source: tests/UtdSV/sync_pulse_synchronizer.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SyncPulseSynchronizerVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sync_pulse_synchronizer.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SyncPulseSynchronizerVTest, ReportsUnsupportedTypespec) {
  // line 46: bw_u1_soff_8x repeater (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soff_8x"), 46, 4), nullptr)
      << "bw_u1_soff_8x at line 46";
  // line 55: bw_u1_scanl_2x lockup (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 55, 4), nullptr)
      << "bw_u1_scanl_2x at line 55";
  // line 61: bw_u1_soff_8x syncff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soff_8x"), 61, 4), nullptr)
      << "bw_u1_soff_8x at line 61";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
