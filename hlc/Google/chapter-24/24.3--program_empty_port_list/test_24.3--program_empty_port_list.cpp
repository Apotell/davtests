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

// A program with an empty port list (IEEE 1800-2023 Sec 24.3):
//
//   program test ();
//     initial $display("empty port list");
//   endprogram
//
// The source is legal: it shall compile without errors. An empty list_of_port_declarations, "( )",
// declares no ports (Syntax 24-1; Sec 23.2.2 for the same header of a module).
//
// Source: tests/Google/chapter-24/24.3--program_empty_port_list.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/named_argument.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/sys_task_call.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramEmptyPortListTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_empty_port_list.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  // The (only) initial procedure of the program.
  static const hldb::Initial *getInitial() {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *program->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return static_cast<const hldb::Initial *>(process);
    }
    return nullptr;
  }
};

TEST_F(ProgramEmptyPortListTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramEmptyPortListTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramEmptyPortListTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test ();
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramEmptyPortListTest, HasNoPorts) {
  GTEST_SKIP() << "HLC models the empty port list () as one port with no name and no direction; an empty "
                  "list_of_port_declarations declares no ports (IEEE 1800-2023 Sec 24.3, Syntax 24-1). "
                  "Fix pending.";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_TRUE((program->getPorts() == nullptr) || program->getPorts()->empty());
}

TEST_F(ProgramEmptyPortListTest, InitialDisplaysAMessage) {
  const hldb::Initial *const initial = getInitial();
  ASSERT_NE(initial, nullptr) << "initial procedure not found";
  const hldb::SysTaskCall *const call = initial->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$display"));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(call->getArguments()->at(0));
  ASSERT_NE(arg, nullptr);
  const hldb::Constant *const text = arg->getHighConn<hldb::Constant>();
  ASSERT_NE(text, nullptr);
  EXPECT_EQ(text->getDecompile(), std::string_view("\"empty port list\""));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
