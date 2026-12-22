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

// A program nested in a module reading a module variable by a hierarchical name (IEEE 1800-2023
// Sec 24.3, Sec 23.6):
//
//   module top;
//     logic flag;
//     initial flag = 1'b1;
//     program p;
//       initial #1 $display("%b", top.flag);
//     endprogram
//   endmodule
//
// The source is legal: it shall compile without errors. top.flag names the variable flag of module top
// (Sec 23.6).
//
// Source: tests/Google/chapter-24/24.3--program_reads_design_signal.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramReadsDesignSignalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_reads_design_signal.hlc"}); }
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

TEST_F(ProgramReadsDesignSignalTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramReadsDesignSignalTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 26: program p;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 26, 11), nullptr) << "p at line 26";
}

TEST_F(ProgramReadsDesignSignalTest, ModuleInitialSetsFlag) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(module);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Assignment *const assign = initials[0]->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("flag", module->getVariables()));
}

TEST_F(ProgramReadsDesignSignalTest, ProgramDisplaysTopFlag) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const p = getNestedP();
  ASSERT_NE(p, nullptr) << "program 'p' shall be nested in module top";
  const std::vector<const hldb::Initial *> initials = getInitials(p);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::DelayControl *const delay = initials[0]->getStmt<hldb::DelayControl>();
  ASSERT_NE(delay, nullptr) << "initial shall hold #1";
  const hldb::SysTaskCall *const display = delay->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "#1 shall control $display";
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  EXPECT_NE(hldb::getActual<hldb::Variable>(display->getArguments()->at(1)->getHighConn()), nullptr)
      << "top.flag shall be the variable flag of module top";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(display->getArguments()->at(1)->getHighConn()),
            hldb::findByName<hldb::Variable>("flag", module->getVariables()))
      << "top.flag shall be the variable flag of module top";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
