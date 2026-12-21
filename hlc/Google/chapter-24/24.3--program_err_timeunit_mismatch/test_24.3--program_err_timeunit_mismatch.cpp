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

// A timeunit declaration repeated in a program with a different value (IEEE 1800-2023 Sec 24.3, Sec 3.14.2.2):
//
//   program test;
//     timeunit 1ns;
//     int count;
//     timeunit 10ns;  // ERR
//     initial count = 1;
//   endprogram
//
// A timeunits_declaration among the program items shall repeat and match a previous timeunits declaration
// in the same time scope (footnote 3 of Syntax 24-1). 10ns does not match 1ns, so the source shall be
// rejected at the second declaration.
//
// Source: tests/Google/chapter-24/24.3--program_err_timeunit_mismatch.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrTimeunitMismatchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_timeunit_mismatch.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrTimeunitMismatchTest, ReportsMismatchedTimeunit) {
  // line 27: timeunit 10ns;
  EXPECT_NE(findEvent(EventType::CompIllegalTimescale, std::string_view("test"), 27, 3), nullptr)
      << "timeunit 10ns does not match the earlier timeunit 1ns";
}

TEST_F(ProgramErrTimeunitMismatchTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 24, 9), nullptr)
      << "test at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
