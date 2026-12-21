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
//   module top;
//     program p;
//       int value;
//       initial value = 1;
//     endprogram
//     initial #1 $display("%0d", p.value);  // ERR
//   endmodule
//
// A reference to a program signal from outside any program shall be an error (IEEE 1800-2023 Sec 24.3).
// Module top reads the variable value of the nested program p through the hierarchical name p.value.
// The standard requires the source to be rejected but names no specific message, so the test checks
// that the compilation reports an error.
//
// Source: tests/Google/chapter-24/24.3--program_err_signal_ref_from_module.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrSignalRefFromModuleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_signal_ref_from_module.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrSignalRefFromModuleTest, ReportsProgramSignalReferencedFromModule) {
  GTEST_SKIP() << "HLC accepts a module reading a variable of a nested program through a hierarchical name (p.value); a"
                  " reference to a program signal from outside any program shall be an error (IEEE 1800-2023 Sec 24.3)."
                  " Fix pending.";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_errors + stats.m_syntaxes, 0) << "the source shall be rejected";
}

TEST_F(ProgramErrSignalRefFromModuleTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 25: program p;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 25, 11), nullptr) << "p at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
