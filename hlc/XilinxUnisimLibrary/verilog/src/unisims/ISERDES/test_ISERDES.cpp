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
// Arguments: ISERDES.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/ISERDES.v
//
// PpUnrecognizedEscapedSequence: the escape is not one of Table 5-1; such a character is treated as if it
// were not escaped (Sec 5.9.1), and HLC warns about it.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ISERDESTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ISERDES.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ISERDESTest, ReportsPpUnrecognizedEscapedSequence) {
  // line 120: $display ("** Error %m \$hold(CLK %d ps, D %d ps, %d ps \)", clk_time, data_time, SIM_HOLD_D_CLK);
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, std::string_view("\\$"), 120, 37), nullptr)
      << "\\$ at line 120";
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, std::string_view("\\)"), 120, 70), nullptr)
      << "\\) at line 120";
  // line 132: $display ("** Error %m \$setup(CLK %d ps, D %d ps, %d ps \)", clk_time, data_time, SIM_SETUP_D_CLK);
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, std::string_view("\\$"), 132, 37), nullptr)
      << "\\$ at line 132";
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, std::string_view("\\)"), 132, 71), nullptr)
      << "\\) at line 132";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
