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
// Arguments: t_display_esc_bad.hlc
// Source: tests/Verilator/t_display_esc_bad.v
//
// PpUnrecognizedEscapedSequence: the escape is not one of Table 5-1; such a character is treated as if it
// were not escaped (Sec 5.9.1), and HLC warns about it.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TDisplayEscBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_display_esc_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TDisplayEscBadTest, ReportsPpUnrecognizedEscapedSequence) {
  // line 8: $display("\x\y\z"); // Illegal escapes
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, std::string_view("\\y"), 8, 20), nullptr)
      << "\\y at line 8";
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, std::string_view("\\z"), 8, 22), nullptr)
      << "\\z at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
