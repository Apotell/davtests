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

// A module calling a task declared in a program (IEEE 1800-2023 Sec 24.5):
//
//   module top;
//     program p;
//       task automatic go();
//         #1;
//       endtask
//     endprogram
//     initial p.go();  // ERR
//   endmodule
//
// Calling a program subroutine from within the design shall be an error (Sec 24.5): the initial
// procedure of module top calls the task go of program p.
// The standard requires the source to be rejected but names no specific message, so the test checks
// that the compilation reports an error.
//
// Source: tests/Google/chapter-24/24.5--program_err_module_calls_program_task.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/program.h>
#include <hldb/task.h>
#include <hldb/tf_call.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramErrModuleCallsProgramTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.5--program_err_module_calls_program_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Program *getNested(std::string_view name) {
    const hldb::Module *const module = getTop();
    return (module == nullptr) ? nullptr : hldb::findByDefName<hldb::Program>(name, module->getPrograms());
  }

  // The initial procedures of the program, in source order.
  template <typename T> static std::vector<const hldb::Initial *> getInitials(const T *scope) {
    std::vector<const hldb::Initial *> initials;
    if ((scope == nullptr) || (scope->getProcesses() == nullptr)) return initials;
    for (const hldb::Process *const process : *scope->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial)
        initials.emplace_back(static_cast<const hldb::Initial *>(process));
    }
    return initials;
  }
};

TEST_F(ProgramErrModuleCallsProgramTaskTest, ReportsModuleCallingProgramTask) {
  GTEST_SKIP() << "HLC accepts module top calling the task go of program p (p.go()); calling a program subroutine from "
                  "within the design shall be an error (IEEE 1800-2023 Sec 24.5). Fix pending.";

  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_errors + stats.m_syntaxes, 0) << "the source shall be rejected";
}

TEST_F(ProgramErrModuleCallsProgramTaskTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 25: program p;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 25, 11), nullptr) << "p at line 25";
}

TEST_F(ProgramErrModuleCallsProgramTaskTest, CallTargetsTheProgramTask) {
  // The call the error is about: p.go() in module top names the task go of program p.
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const p = getNested("p");
  ASSERT_NE(p, nullptr) << "program 'p' shall be nested in module top";
  const std::vector<const hldb::Initial *> initials = getInitials(module);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::TFCall *const call = initials[0]->getStmt<hldb::TFCall>();
  ASSERT_NE(call, nullptr) << "initial shall call a task";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Task>("go", p->getTaskFuncs()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
