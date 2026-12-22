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

// Conditional compilation and `undef (IEEE 1800-2023 Sec 22.5.2, Sec 22.6):
//
//   cond.vh:   `undef RESULT                       // line 1
//              `ifndef INCLUDED `define INCLUDED `define RESULT 1 `else `define RESULT 0 `endif
//   cond.sv:   module top; integer x = 0; integer y = 1;
//              `define GOOD $display("%x %x %d", x, y, `__LINE__); x += 1; $display(x);
//              `define BAD  $display("FAIL line ", `__LINE__);
//              initial begin
//                `include "cond.vh"  $display(`RESULT);   // lines 15-25: five includes, `undef INCLUDED at 21
//                `ifdef / `ifndef / `elsif / `else ladders     // lines 27-135
//              end
//
// - PpUndefUnkownMacro (warning): the first `undef RESULT runs before RESULT is defined; Sec 22.5.2
//   allows a warning for it. Later includes undefine a defined RESULT, so only one is reported.
// - The five $display(`RESULT) print 1, 0, 0, 1, 0: INCLUDED is defined by the first include and
//   undefined again at line 21.
// - Every ladder selects exactly one GOOD and no BAD: 12 GOOD expansions in all.
//
// Source: tests/Zachjs/lex/cond.v

#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/process_stmt.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace hlc {

class CondVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cond_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
  // The statements of the begin-end block of the initial procedure.
  static const hldb::AnyCollection *getStatements() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || (top->getProcesses()->size() != 1)) return nullptr;
    const hldb::Begin *const block = any_cast<hldb::Begin>(top->getProcesses()->at(0)->getStmt());
    return (block == nullptr) ? nullptr : block->getStmts();
  }
  // The arguments of a $display call.
  static std::vector<const hldb::Any *> getDisplayArguments(const hldb::Any *statement) {
    std::vector<const hldb::Any *> arguments;
    const hldb::SysTaskCall *const call = any_cast<hldb::SysTaskCall>(statement);
    if ((call == nullptr) || (call->getName() != "$display")) return arguments;
    if (call->getArguments() != nullptr) {
      for (const hldb::NamedArgument *const argument : *call->getArguments())
        arguments.emplace_back(argument->getHighConn());
    }
    return arguments;
  }
};

TEST_F(CondVTest, ReportsPpUndefUnkownMacro) {
  // cond.vh line 1: `undef RESULT
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("RESULT"), 1, 8), nullptr) << "RESULT at line 1";
}

TEST_F(CondVTest, UndefNotesTheIncludes) {
  const Event *const event = findEvent(EventType::PpUndefUnkownMacro, std::string_view("RESULT"), 1, 8);
  ASSERT_NE(event, nullptr);
  ASSERT_EQ(event->getNotes().size(), 2u);
  // In file included from cond.sv:15
  EXPECT_EQ(event->getNotes()[0].m_line, 15u);
  // In file included from cond.v:2
  EXPECT_EQ(event->getNotes()[1].m_line, 2u);
}

TEST_F(CondVTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(CondVTest, Variables) {
  // lines 3-4: integer x = 0; integer y = 1;
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("x", top->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("y", top->getVariables()), nullptr);
}

TEST_F(CondVTest, ResultOfEachInclude) {
  // lines 16, 18, 20, 23, 25: $display(`RESULT);
  const hldb::AnyCollection *const statements = getStatements();
  ASSERT_NE(statements, nullptr);
  std::vector<std::string_view> results;
  for (const hldb::Any *const statement : *statements) {
    const std::vector<const hldb::Any *> arguments = getDisplayArguments(statement);
    if (arguments.size() != 1) continue;
    if (const hldb::Constant *const value = any_cast<hldb::Constant>(arguments[0]))
      results.emplace_back(value->getDecompile());
  }
  EXPECT_EQ(results, (std::vector<std::string_view>{"1", "0", "0", "1", "0"}));
}

TEST_F(CondVTest, OnlyGoodBranchesAreCompiled) {
  // Each `GOOD is three statements: $display with 4 arguments, x += 1 and $display(x).
  const hldb::AnyCollection *const statements = getStatements();
  ASSERT_NE(statements, nullptr);
  EXPECT_EQ(statements->size(), 5u + (12u * 3u));
  int32_t goods = 0, increments = 0, bads = 0;
  for (const hldb::Any *const statement : *statements) {
    const std::vector<const hldb::Any *> arguments = getDisplayArguments(statement);
    if (arguments.size() == 4) ++goods;
    if ((arguments.size() == 2) && (any_cast<hldb::Constant>(arguments[0]) != nullptr)) ++bads;
    if (const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(statement)) {
      EXPECT_EQ(assignment->getOpType(), vpiAddOp);
      EXPECT_NE(hldb::getActual<hldb::Variable>(assignment->getLhs()), nullptr);
      EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()),
                hldb::findByName<hldb::Variable>("x", getTop()->getVariables()));
      ++increments;
    }
  }
  EXPECT_EQ(goods, 12);
  EXPECT_EQ(increments, 12);
  EXPECT_EQ(bads, 0) << "a `BAD from an unselected branch was compiled";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
