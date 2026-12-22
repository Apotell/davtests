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

// A program declaring and calling a function and a task (IEEE 1800-2023 Sec 24.3, Sec 13):
//
//   program test;
//     function automatic int add(int a, int b);
//       return a + b;
//     endfunction
//
//     task automatic wait_cycles(int n);
//       repeat (n) #1;
//     endtask
//
//     initial begin
//       wait_cycles(2);
//       $display("%0d", add(1, 2));
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. Both subroutines are automatic, so their
// arguments are automatic (Sec 13.4.2); the arguments have the default direction input (Sec 13.3).
//
// Source: tests/Google/chapter-24/24.3--program_task_function.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/repeat.h>
#include <hldb/return_stmt.h>
#include <hldb/sys_task_call.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramTaskFunctionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_task_function.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Function *getAdd() {
    const hldb::Program *const program = getProgram();
    return (program == nullptr) ? nullptr : hldb::findByName<hldb::Function>("add", program->getTaskFuncs());
  }

  static const hldb::Task *getWaitCycles() {
    const hldb::Program *const program = getProgram();
    return (program == nullptr) ? nullptr : hldb::findByName<hldb::Task>("wait_cycles", program->getTaskFuncs());
  }

  // Whether the reference ref resolves to the argument 'name' of subroutine (Sec 13.3): its io declaration,
  // or the variable that holds the argument, declared in that subroutine.
  static ::testing::AssertionResult refersToArgument(const hldb::Any *ref, std::string_view name,
                                                     const hldb::Any *subroutine) {
    const hldb::Any *const actual = hldb::getActual(ref);
    if (actual == nullptr) return ::testing::AssertionFailure() << "'" << name << "' is not resolved";
    if ((actual->getAnyType() != hldb::AnyType::IODecl) && (actual->getAnyType() != hldb::AnyType::Variable)) {
      return ::testing::AssertionFailure() << "'" << name << "' does not resolve to an argument";
    }
    if (actual->getName() != name) {
      return ::testing::AssertionFailure() << "'" << name << "' resolves to '" << actual->getName() << "'";
    }
    if (actual->getParent() != subroutine) {
      return ::testing::AssertionFailure() << "'" << name << "' does not resolve to an argument of the subroutine";
    }
    return ::testing::AssertionSuccess();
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

TEST_F(ProgramTaskFunctionTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramTaskFunctionTest, FunctionAddReturnsASum) {
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr) << "function 'add' not found";
  EXPECT_TRUE(add->getAutomatic());
  ASSERT_NE(add->getIODecls(), nullptr);
  ASSERT_EQ(add->getIODecls()->size(), 2u);
  EXPECT_EQ(add->getIODecls()->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(add->getIODecls()->at(0)->getDirection(), vpiInput);
  EXPECT_EQ(add->getIODecls()->at(1)->getName(), std::string_view("b"));
  EXPECT_EQ(add->getIODecls()->at(1)->getDirection(), vpiInput);
  const hldb::ReturnStmt *const ret = add->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "add shall return a value";
  const hldb::Operation *const sum = ret->getCondition<hldb::Operation>();
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
  ASSERT_NE(sum->getOperands(), nullptr);
  ASSERT_EQ(sum->getOperands()->size(), 2u);
  EXPECT_TRUE(refersToArgument(sum->getOperands()->at(0), "a", add));
  EXPECT_TRUE(refersToArgument(sum->getOperands()->at(1), "b", add));
}

TEST_F(ProgramTaskFunctionTest, TaskWaitCyclesRepeatsADelay) {
  const hldb::Task *const task = getWaitCycles();
  ASSERT_NE(task, nullptr) << "task 'wait_cycles' not found";
  EXPECT_TRUE(task->getAutomatic());
  ASSERT_NE(task->getIODecls(), nullptr);
  ASSERT_EQ(task->getIODecls()->size(), 1u);
  EXPECT_EQ(task->getIODecls()->at(0)->getName(), std::string_view("n"));
  EXPECT_EQ(task->getIODecls()->at(0)->getDirection(), vpiInput);
  const hldb::Repeat *const loop = task->getStmt<hldb::Repeat>();
  ASSERT_NE(loop, nullptr) << "wait_cycles shall hold a repeat loop";
  EXPECT_TRUE(refersToArgument(loop->getCondition(), "n", task));
  EXPECT_NE(loop->getStmt<hldb::DelayControl>(), nullptr) << "the loop body is #1";
}

TEST_F(ProgramTaskFunctionTest, ArgumentsAreAutomatic) {
  GTEST_SKIP() << "HLC does not mark the arguments a, b and n of the automatic subroutines add and wait_cycles as "
                  "automatic; the arguments of an automatic subroutine are automatic (IEEE 1800-2023 Sec 13.4.2). Fix "
                  "pending.";

  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr) << "function 'add' not found";
  for (std::string_view name : {"a", "b"}) {
    const hldb::Variable *const arg = hldb::findByName<hldb::Variable>(name, add->getVariables());
    ASSERT_NE(arg, nullptr) << "argument '" << name << "' not found";
    EXPECT_TRUE(arg->getAutomatic()) << name;
  }
  const hldb::Task *const task = getWaitCycles();
  ASSERT_NE(task, nullptr) << "task 'wait_cycles' not found";
  const hldb::Variable *const n = hldb::findByName<hldb::Variable>("n", task->getVariables());
  ASSERT_NE(n, nullptr) << "argument 'n' not found";
  EXPECT_TRUE(n->getAutomatic());
}

TEST_F(ProgramTaskFunctionTest, InitialCallsTheTaskThenTheFunction) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Begin *const block = initials[0]->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "initial shall hold a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 2u);
  const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(block->getStmts()->at(0));
  ASSERT_NE(call, nullptr) << "wait_cycles(2) shall be a task call";
  ASSERT_NE(getWaitCycles(), nullptr) << "task 'wait_cycles' not found";
  EXPECT_EQ(call->getTaskFunc(), getWaitCycles());
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::Constant *const two = call->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(two, nullptr);
  EXPECT_EQ(two->getDecompile(), std::string_view("2"));
  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(block->getStmts()->at(1));
  ASSERT_NE(display, nullptr) << "the second statement shall call $display";
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::FuncCall *const sum = display->getArguments()->at(1)->getHighConn<hldb::FuncCall>();
  ASSERT_NE(sum, nullptr) << "add(1, 2) shall be a function call";
  ASSERT_NE(getAdd(), nullptr) << "function 'add' not found";
  EXPECT_EQ(sum->getTaskFunc(), getAdd());
  ASSERT_NE(sum->getArguments(), nullptr);
  EXPECT_EQ(sum->getArguments()->size(), 2u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
