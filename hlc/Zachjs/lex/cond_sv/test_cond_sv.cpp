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
// Arguments: cond_sv.hlc
// Source: tests/Zachjs/lex/cond.vh
//
// PpUndefUnkownMacro: an attempt to undefine a text macro that was not defined can issue a warning
// (Sec 22.5.2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CondSvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cond_sv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CondSvTest, ReportsPpUndefUnkownMacro) {
  // line 1: `undef RESULT
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("RESULT"), 1, 8), nullptr) << "RESULT at line 1";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
