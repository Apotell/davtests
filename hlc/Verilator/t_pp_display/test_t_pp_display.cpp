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
// Arguments: t_pp_display.hlc
// Source: tests/Verilator/t_pp_display.v
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TPpDisplayTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_pp_display.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TPpDisplayTest, ReportsPpMacroUnusedArgument) {
  // line 20: `define left(m,left) m // The 'left' as the variable name shouldn't match the "left" in the `" string
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("left"), 20, 9), nullptr) << "left at line 20";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
