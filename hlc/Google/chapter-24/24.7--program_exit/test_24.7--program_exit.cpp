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

// $exit called from an initial procedure of a program (IEEE 1800-2023 Sec 24.7):
//
//   program test;
//     initial begin
//       $display("before exit");
//       $exit();
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. $exit is a system task (Sec 24.7).
//
// Source: tests/Google/chapter-24/24.7--program_exit.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/program.h>
#include <hldb/sys_task_call.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramExitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.7--program_exit.hlc"}); }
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

TEST_F(ProgramExitTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramExitTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramExitTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramExitTest, InitialDisplaysThenCallsExit) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Begin *const block = initials[0]->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "initial shall hold a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 2u);
  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(block->getStmts()->at(0));
  ASSERT_NE(display, nullptr);
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  const hldb::SysTaskCall *const exit = any_cast<hldb::SysTaskCall>(block->getStmts()->at(1));
  ASSERT_NE(exit, nullptr) << "$exit() shall be a system task call";
  EXPECT_EQ(exit->getName(), std::string_view("$exit"));
  EXPECT_TRUE((exit->getArguments() == nullptr) || exit->getArguments()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
