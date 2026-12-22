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

// A program calling a task of the enclosing module by a hierarchical name (IEEE 1800-2023 Sec 24.5):
//
//   module top;
//     logic a;
//     logic b;
//     task T;
//       a = b;
//       #5;
//       b <= 1'b1;
//     endtask
//     program p;
//       initial top.T();
//     endprogram
//   endmodule
//
// The source is legal: a program may call tasks in the design (Sec 24.5), so it shall compile without
// errors. top.T() calls the task T of module top.
//
// Source: tests/Google/chapter-24/24.5--program_calls_module_task.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>
#include <hldb/tf_call.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramCallsModuleTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.5--program_calls_module_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Program *getNestedP() {
    const hldb::Module *const owner = getTop();
    return (owner == nullptr) ? nullptr : hldb::findByDefName<hldb::Program>("p", owner->getPrograms());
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

TEST_F(ProgramCallsModuleTaskTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramCallsModuleTaskTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 31: program p;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 31, 11), nullptr) << "p at line 31";
}

TEST_F(ProgramCallsModuleTaskTest, ModuleTaskHasThreeStatements) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Task *const task = hldb::findByName<hldb::Task>("T", module->getTaskFuncs());
  ASSERT_NE(task, nullptr) << "task 'T' not found";
  const hldb::Begin *const body = task->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "the statements of task T";
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 3u);
  const hldb::Assignment *const first = any_cast<hldb::Assignment>(body->getStmts()->at(0));
  ASSERT_NE(first, nullptr);
  EXPECT_TRUE(first->getBlocking());
  EXPECT_NE(hldb::getActual<hldb::Variable>(first->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(first->getLhs()),
            hldb::findByName<hldb::Variable>("a", module->getVariables()));
  EXPECT_NE(hldb::getActual<hldb::Variable>(first->getRhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(first->getRhs()),
            hldb::findByName<hldb::Variable>("b", module->getVariables()));
  EXPECT_EQ(body->getStmts()->at(1)->getAnyType(), hldb::AnyType::DelayControl);
  const hldb::Assignment *const last = any_cast<hldb::Assignment>(body->getStmts()->at(2));
  ASSERT_NE(last, nullptr);
  EXPECT_FALSE(last->getBlocking()) << "b <= 1'b1 is a nonblocking assignment";
  EXPECT_NE(hldb::getActual<hldb::Variable>(last->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(last->getLhs()),
            hldb::findByName<hldb::Variable>("b", module->getVariables()));
}

TEST_F(ProgramCallsModuleTaskTest, ProgramCallsTheModuleTask) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const p = getNestedP();
  ASSERT_NE(p, nullptr) << "program 'p' shall be nested in module top";
  const std::vector<const hldb::Initial *> initials = getInitials(p);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::TFCall *const call = initials[0]->getStmt<hldb::TFCall>();
  ASSERT_NE(call, nullptr) << "initial shall call a task";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Task>("T", module->getTaskFuncs()))
      << "top.T() shall call the task T of module top";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
