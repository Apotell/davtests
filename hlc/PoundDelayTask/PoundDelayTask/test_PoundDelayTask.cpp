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

// Tests for tests/PoundDelayTask/dut.sv
//
//    1  module m;
//    2      task t;
//    3          $display("I'm task t!");
//    4      endtask
//    6      initial begin
//    7          #1 t;
//    8      end
//    9  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 13.3: t is a task with no arguments whose body calls the system task $display (21.2.1).
//   - 9.4.1: "#1 t;" is a delay control #1 applied to the statement "t;"; 13.3: "t;" enables the
//     task t, so the call binds to the task declared in m. A task without arguments may be
//     enabled without parentheses.
//   - 9.2.1: the delay sits in an initial procedure's begin-end block.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, TaskTDisplaysAMessage, InitialHasOneDelayedStatement,
//     DelayIsOne, DelayedStatementCallsTaskT.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/sys_task_call.h>
#include <hldb/task.h>
#include <hldb/task_call.h>

#include <string_view>

namespace hlc {

class PoundDelayTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PoundDelayTask.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getM() { return hldb::findByDefName<hldb::Module>("m", m_design->getAllModules()); }

  static const hldb::Task *getT() {
    const hldb::Module *const m = getM();
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Task>("t", m->getTaskFuncs());
  }

  static const hldb::DelayControl *getDelay() {
    const hldb::Module *const m = getM();
    if ((m == nullptr) || (m->getProcesses() == nullptr) || (m->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const initial = any_cast<hldb::Initial>(m->getProcesses()->at(0));
    if (initial == nullptr) return nullptr;
    const hldb::Begin *const body = any_cast<hldb::Begin>(initial->getStmt());
    if ((body == nullptr) || (body->getStmts() == nullptr) || (body->getStmts()->size() != 1)) return nullptr;
    return any_cast<hldb::DelayControl>(body->getStmts()->at(0));
  }
};

TEST_F(PoundDelayTaskTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PoundDelayTaskTest, TaskTDisplaysAMessage) {
  const hldb::Task *const t = getT();
  ASSERT_NE(t, nullptr);
  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(t->getStmt());
  ASSERT_NE(display, nullptr) << "the body of t is $display(...)";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 1u);
  const hldb::Constant *const text = any_cast<hldb::Constant>(display->getArguments()->at(0)->getHighConn());
  ASSERT_NE(text, nullptr);
  EXPECT_NE(text->getValue().find("I'm task t!"), std::string_view::npos) << text->getValue();
}

TEST_F(PoundDelayTaskTest, InitialHasOneDelayedStatement) {
  EXPECT_NE(getDelay(), nullptr) << "initial begin #1 t; end";
}

TEST_F(PoundDelayTaskTest, DelayIsOne) {
  const hldb::DelayControl *const delay = getDelay();
  ASSERT_NE(delay, nullptr);
  const hldb::Constant *const value = any_cast<hldb::Constant>(delay->getDelay());
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("1"));
}

TEST_F(PoundDelayTaskTest, DelayedStatementCallsTaskT) {
  const hldb::DelayControl *const delay = getDelay();
  ASSERT_NE(delay, nullptr);
  const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(delay->getStmt());
  ASSERT_NE(call, nullptr) << "the delayed statement is the task enable t";
  EXPECT_EQ(call->getName(), std::string_view("t"));
  ASSERT_NE(getT(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getT());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
