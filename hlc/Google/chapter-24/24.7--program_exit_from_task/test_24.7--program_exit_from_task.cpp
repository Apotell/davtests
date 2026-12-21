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

// $exit called from a task of a program (IEEE 1800-2023 Sec 24.7):
//
//   program test;
//     task automatic stop_all();
//       $exit();
//     endtask
//     initial stop_all();
//   endprogram
//
// The source is legal: it shall compile without errors. The initial procedure calls the task stop_all,
// whose body is the system task $exit (Sec 24.7).
//
// Source: tests/Google/chapter-24/24.7--program_exit_from_task.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/program.h>
#include <hldb/sys_task_call.h>
#include <hldb/task.h>
#include <hldb/task_call.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramExitFromTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.7--program_exit_from_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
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

TEST_F(ProgramExitFromTaskTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramExitFromTaskTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramExitFromTaskTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramExitFromTaskTest, TaskStopAllCallsExit) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Task *const task = hldb::findByName<hldb::Task>("stop_all", program->getTaskFuncs());
  ASSERT_NE(task, nullptr) << "task 'stop_all' not found";
  EXPECT_TRUE(task->getAutomatic());
  const hldb::SysTaskCall *const exit = task->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(exit, nullptr) << "the body of stop_all shall be $exit()";
  EXPECT_EQ(exit->getName(), std::string_view("$exit"));
}

TEST_F(ProgramExitFromTaskTest, InitialCallsStopAll) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::TaskCall *const call = initials[0]->getStmt<hldb::TaskCall>();
  ASSERT_NE(call, nullptr) << "initial shall call a task";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Task>("stop_all", program->getTaskFuncs()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
