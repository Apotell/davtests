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

// Blocking and nonblocking assignments in a program (IEEE 1800-2023 Sec 24.3, Sec 10.4):
//
//   program test;
//     logic a;
//     logic b;
//     initial begin
//       a = 1'b1;
//       b <= a;
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. The block holds a blocking assignment of 1'b1
// to a, then a nonblocking assignment of a to b.
//
// Source: tests/Google/chapter-24/24.3--program_nonblocking_assign.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramNonblockingAssignTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_nonblocking_assign.hlc"}); }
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

TEST_F(ProgramNonblockingAssignTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramNonblockingAssignTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramNonblockingAssignTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramNonblockingAssignTest, BlockingThenNonblockingAssignment) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", program->getVariables());
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", program->getVariables());
  ASSERT_NE(a, nullptr) << "variable 'a' not found";
  ASSERT_NE(b, nullptr) << "variable 'b' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Begin *const block = initials[0]->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "initial shall hold a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 2u);
  {
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(block->getStmts()->at(0));
    ASSERT_NE(assign, nullptr);
    EXPECT_TRUE(assign->getBlocking());
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()), a);
    const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
    ASSERT_NE(rhs, nullptr) << "a shall be assigned a constant";
    EXPECT_EQ(rhs->getDecompile(), std::string_view("1'b1"));
  }
  const hldb::Assignment *const nba = any_cast<hldb::Assignment>(block->getStmts()->at(1));
  ASSERT_NE(nba, nullptr);
  EXPECT_FALSE(nba->getBlocking()) << "b <= a is a nonblocking assignment";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(nba->getLhs()), b);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(nba->getRhs()), a);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
