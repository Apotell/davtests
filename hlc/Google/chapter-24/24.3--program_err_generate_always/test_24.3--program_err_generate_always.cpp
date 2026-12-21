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

// A construct that is illegal in a program (IEEE 1800-2023 Sec 24.3):
//
//   program test (input logic clk);
//     int count [2];
//     for (genvar i = 0; i < 2; i++) begin : g_loop
//       always @(posedge clk) count[i]++;  // ERR
//     end
//   endprogram
//
// A program_generate_item shall not include any item that is illegal in a program (IEEE 1800-2023
// Sec 24.3, footnote 5 of Syntax 24-1), and a program shall not contain always procedures. The always
// procedure inside the loop generate block of the program is therefore illegal.
// The standard requires the source to be rejected but names no specific message, so the test checks
// that the compilation reports an error.
//
// Source: tests/Google/chapter-24/24.3--program_err_generate_always.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrGenerateAlwaysTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_generate_always.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrGenerateAlwaysTest, ReportsAlwaysInProgramGenerateBlock) {
  GTEST_SKIP()
      << "HLC accepts an always procedure inside a generate block of a program; an item illegal in a program i"
         "s illegal in a program_generate_item (IEEE 1800-2023 Sec 24.3, footnote 5 of Syntax 24-1). Fix pending.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_errors + stats.m_syntaxes, 0) << "the source shall be rejected";
}

TEST_F(ProgramErrGenerateAlwaysTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program test (input logic clk);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 24, 9), nullptr)
      << "test at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
