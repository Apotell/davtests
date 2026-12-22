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

// A program with timeunit and timeprecision declarations (IEEE 1800-2023 Sec 24.3, Sec 3.14.2.2):
//
//   program test;
//     timeunit 1ns;
//     timeprecision 1ps;
//     initial #1 $display("one ns");
//   endprogram
//
// The source is legal: it shall compile without errors. The time unit of the program is 1ns (10^-9 s)
// and its precision 1ps (10^-12 s).
//
// Source: tests/Google/chapter-24/24.3--program_timeunits.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/program.h>
#include <hldb/sys_task_call.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramTimeunitsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_timeunits.hlc"}); }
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

TEST_F(ProgramTimeunitsTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramTimeunitsTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramTimeunitsTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramTimeunitsTest, TimeUnitAndPrecision) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getTimeUnit(), -9) << "timeunit 1ns";
  EXPECT_EQ(program->getTimePrecision(), -12) << "timeprecision 1ps";
}

TEST_F(ProgramTimeunitsTest, InitialDelaysOneUnitThenDisplays) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::DelayControl *const delay = initials[0]->getStmt<hldb::DelayControl>();
  ASSERT_NE(delay, nullptr) << "initial shall hold #1";
  const hldb::Constant *const amount = delay->getDelay<hldb::Constant>();
  ASSERT_NE(amount, nullptr);
  EXPECT_EQ(amount->getDecompile(), std::string_view("1"));
  const hldb::SysTaskCall *const display = delay->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "#1 shall control $display";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
