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
// Arguments: Scr1.hlc
// Source: tests/Scr1/src/includes/scr1_arch_description.svh
//
// PpUndefUnkownMacro: `undef of a macro that is not defined at that point (Sec 22.5.2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Scr1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Scr1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Scr1Test, ReportsPpUndefUnkownMacro) {
  // line 57: `undef SCR1_RVE_EXT
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("SCR1_RVE_EXT"), 57, 11), nullptr)
      << "SCR1_RVE_EXT at line 57";
  // line 63: `undef SCR1_CLKCTRL_EN
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("SCR1_CLKCTRL_EN"), 63, 11), nullptr)
      << "SCR1_CLKCTRL_EN at line 63";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
