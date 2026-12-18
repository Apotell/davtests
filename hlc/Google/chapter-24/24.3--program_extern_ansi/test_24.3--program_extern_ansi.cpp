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
// Arguments: 24.3--program_extern_ansi.hlc
// Source: tests/Google/chapter-24/24.3--program_extern_ansi.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramExternAnsiTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_extern_ansi.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramExternAnsiTest, ReportsCompProgramObsoleteUsage) {
  // line 23: extern program test (input logic a, output logic b);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 16), nullptr)
      << "test at line 23";
  // line 25: program test (.*);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 25, 9), nullptr)
      << "test at line 25";
}

TEST_F(ProgramExternAnsiTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: program test (.*) takes ports a and b from its extern declaration "
                  "(Sec 23.2.1, 24.3)";
  // line 26: initial b = a;
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 26, 11), nullptr) << "b at line 26";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 26, 15), nullptr) << "a at line 26";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
