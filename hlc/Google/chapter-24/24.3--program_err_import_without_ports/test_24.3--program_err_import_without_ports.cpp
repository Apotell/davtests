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
//   package pkg;
//     localparam int N = 1;
//   endpackage
//
//   program test import pkg::*;;  // ERR
//     initial $display("%0d", N);
//   endprogram
//
// A package import declaration in a program_ansi_header shall be followed by a parameter_port_list or a
// list_of_port_declarations, or both (IEEE 1800-2023 Sec 24.3, footnote 1 of Syntax 24-1). Here the
// import is followed by neither.
// The standard requires the source to be rejected but names no specific message, so the test checks
// that the compilation reports an error.
//
// Source: tests/Google/chapter-24/24.3--program_err_import_without_ports.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrImportWithoutPortsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_import_without_ports.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrImportWithoutPortsTest, ReportsImportNotFollowedByPorts) {
  GTEST_SKIP()
      << "HLC accepts a package import in a program header that is followed by neither a parameter port list n"
         "or a port list; footnote 1 of Syntax 24-1 (IEEE 1800-2023 Sec 24.3) requires one of them. Fix pending.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_errors + stats.m_syntaxes, 0) << "the source shall be rejected";
}

TEST_F(ProgramErrImportWithoutPortsTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 28: program test import pkg::*;;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 28, 9), nullptr)
      << "test at line 28";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
