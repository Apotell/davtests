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
// Arguments: t_display_bad.hlc
// Source: tests/Verilator/t_display_bad.v
//
// CompFormatArgumentMismatch: each format specification of a display task needs a matching argument
// (Sec 21.2.1.2); %x has none.
// CompIllegalFormatSpecifier: %q is not a format specification of the display tasks (Sec 21.2.1.2,
// Table 21-2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TDisplayBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_display_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TDisplayBadTest, ReportsCompFormatArgumentMismatch) {
  // line 10: $display("%x"); // Too few
  EXPECT_NE(findEvent(EventType::CompFormatArgumentMismatch, std::string_view("t"), 10, 7), nullptr) << "t at line 10";
}

TEST_F(TDisplayBadTest, ReportsCompIllegalFormatSpecifier) {
  // line 12: $display("%q"); // Bad escape
  EXPECT_NE(findEvent(EventType::CompIllegalFormatSpecifier, std::string_view("t"), 12, 7), nullptr) << "t at line 12";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
