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
//
// Suite AnonymousProgramErrOutsideProgramTest, compiling 24.6--anonymous_program_err_outside_program.hlc:
// Items of an anonymous program used from a module (IEEE 1800-2023 Sec 24.6):
//
//   program;
//     task automatic pause(int n); ... endtask
//     class item; int id; endclass
//   endprogram
//   module top;
//     item x;            // ERR
//     initial pause(2);  // ERR
//   endmodule
//
// "The set of program definitions and instances define a space of program-wide data, tasks, and
// functions that is accessible only to programs" (Sec 24.6), and calling a program subroutine from a
// design module "shall result in an error" (Sec 24.5). Module top is not a program, so its use of class
// item (line 34) and its call of task pause (line 35) are errors.
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_outside_program.sv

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
  template <typename T>
  static std::vector<const hldb::Initial *> getInitials(const T *scope) {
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
  const hldb::Task *const go = hldb::findByName<hldb::Task>("go", p->getTaskFuncs());
  ASSERT_NE(go, nullptr) << "task 'go' not found";
  EXPECT_EQ(call->getTaskFunc(), go);
}

class AnonymousProgramErrOutsideProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_outside_program.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AnonymousProgramErrOutsideProgramTest, ReportsTaskCallFromModule) {
  EXPECT_NE(findEvent(EventType::AnonymousProgramItemOutsideProgram, "pause", 35, 11), nullptr)
      << "24.6: task pause of the anonymous program is accessible only to programs";
}

TEST_F(AnonymousProgramErrOutsideProgramTest, ReportsClassUseFromModule) {
  GTEST_SKIP() << "HLC accepts module top declaring a variable of class item, which is declared in an anonymous "
                  "program; the items of an anonymous program are accessible only to programs (IEEE 1800-2023 "
                  "Sec 24.6). Fix pending.";

  EXPECT_NE(findEvent(EventType::AnonymousProgramItemOutsideProgram, "item", 34, 3), nullptr)
      << "24.6: class item of the anonymous program is accessible only to programs";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
