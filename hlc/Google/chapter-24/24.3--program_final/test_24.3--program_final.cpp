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

// A final procedure in a program (IEEE 1800-2023 Sec 24.3, Sec 9.2.3):
//
//   program test;
//     int count;
//     initial count = 3;
//     final $display("count=%0d", count);
//   endprogram
//
// The source is legal: it shall compile without errors. A final procedure is a program item (Syntax
// 24-1, non_port_program_item: final_construct). The program holds an initial and a final procedure,
// both referring to its variable count.
//
// Source: tests/Google/chapter-24/24.3--program_final.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/final_stmt.h>
#include <hldb/initial.h>
#include <hldb/named_argument.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramFinalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_final.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  // The procedure of the given class among the processes of the program.
  static const hldb::Process *findProcess(hldb::AnyType type) {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *program->getProcesses()) {
      if (process->getAnyType() == type) return process;
    }
    return nullptr;
  }
};

TEST_F(ProgramFinalTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramFinalTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramFinalTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramFinalTest, InitialAssignsThree) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Initial *const initial = any_cast<hldb::Initial>(findProcess(hldb::AnyType::Initial));
  ASSERT_NE(initial, nullptr) << "initial procedure not found";
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("count", program->getVariables()));
  const hldb::Constant *const three = assign->getRhs<hldb::Constant>();
  ASSERT_NE(three, nullptr);
  EXPECT_EQ(three->getDecompile(), std::string_view("3"));
}

TEST_F(ProgramFinalTest, FinalDisplaysCount) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::FinalStmt *const final = any_cast<hldb::FinalStmt>(findProcess(hldb::AnyType::FinalStmt));
  ASSERT_NE(final, nullptr) << "final procedure not found";
  const hldb::SysTaskCall *const call = final->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$display"));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 2u);
  const hldb::NamedArgument *const format = any_cast<hldb::NamedArgument>(call->getArguments()->at(0));
  ASSERT_NE(format, nullptr);
  ASSERT_NE(format->getHighConn<hldb::Constant>(), nullptr);
  EXPECT_EQ(format->getHighConn<hldb::Constant>()->getDecompile(), std::string_view("\"count=%0d\""));
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(call->getArguments()->at(1));
  ASSERT_NE(arg, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(arg->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(arg->getHighConn()),
            hldb::findByName<hldb::Variable>("count", program->getVariables()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
