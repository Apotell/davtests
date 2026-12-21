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
//     int count;
//     always @(posedge clk) count++;  // ERR
//   endprogram
//
// An always procedure is not a program item: a program shall not contain always procedures (IEEE 1800-2023
// Sec 24.3; non_port_program_item, Syntax 24-1, has no always_construct).
// The grammar of a program has no such item, so the source shall be rejected with a syntax error at
// the illegal item.
//
// Source: tests/Google/chapter-24/24.3--program_err_always.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrAlwaysTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_always.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrAlwaysTest, ReportsSyntaxErrorOnAlways) {
  // line 26: always @(posedge clk) count++;
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 2), nullptr) << "syntax error at line 26";
}

TEST_F(ProgramErrAlwaysTest, ReportsCompProgramObsoleteUsage) {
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
