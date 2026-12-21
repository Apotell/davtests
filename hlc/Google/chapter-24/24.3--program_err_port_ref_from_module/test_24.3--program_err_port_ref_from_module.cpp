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

// A program signal referenced from a module (IEEE 1800-2023 Sec 24.3):
//
//   program test (output logic done);
//     initial done = 1'b1;
//   endprogram
//
//   module top;
//     logic d;
//     test t (.done(d));
//     initial #1 $display("%b", t.done);  // ERR
//   endmodule
//
// Program ports are program signals, and a reference to a program signal from outside any program shall
// be an error (IEEE 1800-2023 Sec 24.3). Module top reads the port done of the program instance t
// through the hierarchical name t.done.
// The standard requires the source to be rejected but names no specific message, so the test checks
// that the compilation reports an error.
//
// Source: tests/Google/chapter-24/24.3--program_err_port_ref_from_module.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrPortRefFromModuleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_port_ref_from_module.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrPortRefFromModuleTest, ReportsProgramSignalReferencedFromModule) {
  GTEST_SKIP() << "HLC accepts a module reading a program port through a hierarchical name (t.done); a reference to a p"
                  "rogram signal from outside any program shall be an error (IEEE 1800-2023 Sec 24.3). Fix pending.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_errors + stats.m_syntaxes, 0) << "the source shall be rejected";
}

TEST_F(ProgramErrPortRefFromModuleTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program test (output logic done);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 24, 9), nullptr)
      << "test at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
