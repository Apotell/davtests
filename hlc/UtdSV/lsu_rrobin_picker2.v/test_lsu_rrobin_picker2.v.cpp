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
// Arguments: lsu_rrobin_picker2.v.hlc
// Source: tests/UtdSV/lsu_rrobin_picker2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuRrobinPicker2VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_rrobin_picker2.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuRrobinPicker2VTest, ReportsUnsupportedTypespec) {
  // line 76: dffrl_async rstff(.din (grst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 76, 5), nullptr)
      << "dffrl_async at line 76";
  // line 133: dff_s #(4) ff_pick_rrobin (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 133, 1), nullptr)
      << "dff_s at line 133";
  // line 160: dff_s #(1) ff_events_pick_dir (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 160, 4), nullptr)
      << "dff_s at line 160";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
