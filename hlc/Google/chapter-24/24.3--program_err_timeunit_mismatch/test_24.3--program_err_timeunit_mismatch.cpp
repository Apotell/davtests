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
// Arguments: 24.3--program_err_timeunit_mismatch.hlc
// Source: tests/Google/chapter-24/24.3--program_err_timeunit_mismatch.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.
// CompIllegalTimescale: a repeated timeunit declaration shall match the previous one in the same time
// scope (Syntax 24-1, footnote).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrTimeunitMismatchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_timeunit_mismatch.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrTimeunitMismatchTest, ReportsCompProgramObsoleteUsage) {
  // line 24: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 24, 9), nullptr)
      << "test at line 24";
}

TEST_F(ProgramErrTimeunitMismatchTest, ReportsCompIllegalTimescale) {
  // line 27: timeunit 10ns; // ERR: does not match the previous timeunit
  EXPECT_NE(findEvent(EventType::CompIllegalTimescale, std::string_view("test"), 27, 3), nullptr) << "test at line 27";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
