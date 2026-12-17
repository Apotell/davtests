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
// Arguments: 24.5--program_calls_other_program.hlc
// Source: tests/Google/chapter-24/24.5--program_calls_other_program.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramCallsOtherProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.5--program_calls_other_program.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramCallsOtherProgramTest, ReportsCompProgramObsoleteUsage) {
  // line 24: program p1;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p1"), 24, 11), nullptr) << "p1 at line 24";
  // line 29: program p2;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p2"), 29, 11), nullptr) << "p2 at line 29";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
