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

// A program that is never instantiated, next to an empty module (IEEE 1800-2023 Sec 24.3, Sec 23.3.1):
//
//   program test;
//     initial $display("implicit instance");
//   endprogram
//
//   module top;
//   endmodule
//
// The source is legal: it shall compile without errors. A program that is not instantiated is
// implicitly instantiated once as a top-level instance (Sec 24.3), as module top is.
//
// Source: tests/Google/chapter-24/24.3--program_top_level_implicit.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/program.h>
#include <hldb/ref_instance.h>
#include <hldb/sys_task_call.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramTopLevelImplicitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_top_level_implicit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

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

TEST_F(ProgramTopLevelImplicitTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramTopLevelImplicitTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramTopLevelImplicitTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramTopLevelImplicitTest, ModuleTopIsDeclared) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  EXPECT_TRUE((module->getRefInstances() == nullptr) || module->getRefInstances()->empty())
      << "module top instantiates nothing";
}

TEST_F(ProgramTopLevelImplicitTest, InitialDisplaysAString) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::SysTaskCall *const display = initials[0]->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "initial shall call $display";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 1u);
  const hldb::Constant *const text = display->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(text, nullptr);
  EXPECT_EQ(text->getConstType(), vpiStringConst);
  EXPECT_EQ(text->getDecompile(), std::string_view("\"implicit instance\""));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
