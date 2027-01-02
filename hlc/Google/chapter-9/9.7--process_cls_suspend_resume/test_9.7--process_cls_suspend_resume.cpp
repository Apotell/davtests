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

// Source under test: tests/Google/chapter-9/9.7--process_cls_suspend_resume.sv
//
//   module process_tb ();
//   	task automatic test (int N);
//   		process job[] = new [N];
//
//   		foreach(job[i])
//   			fork
//   				automatic int k = i;
//   				begin
//   					job[k] = process::self();
//   					job[k].suspend();
//   					$display("process %d", k);
//   				end
//   			join_none
//
//   		foreach(job[i])
//   			wait(job[i] != null);
//
//   		foreach(job[i])
//   			job[i].resume();
//
//   		job[1].await();
//
//   		foreach(job[i])
//   			if(job[i].status != process::FINISHED)
//   				job[i].kill();
//   	endtask
//
//   	initial begin
//   		test(8);
//   	end
//
//   endmodule
//
// IEEE 1800-2023 clause tested: 9.7 "Process class". This is the most
// complete of the four 9.7 files in this chapter: each forked branch
// captures its own handle AND immediately suspends itself
// (`job[k].suspend();`); the parent then waits for every handle to be
// captured, resumes every one of them in a THIRD foreach loop
// (`job[i].resume();`, not present in the sibling _await/_kill files),
// awaits process 1, and finally kills any process not yet finished.
//
// Checked:
//   - module process_tb exists.
//   - task "test" is a Task (extends TaskFunc directly, vpiTask) found
//     via Instance::getTaskFuncs() (a TaskFuncCollection, inherited
//     since Module extends Instance) -- NOT via TaskDecl/Instance::
//     getTaskFuncDecls(), which models class-method prototypes and does
//     not apply to a plain module-level task (see
//     9.7--process_cls_self.sv's comment for the detailed reasoning).
//     getAutomatic() == true, with exactly one IODecl "N" (getDirection()
//     == vpiInput).
//   - "process job[]" is a Variable (built-in class-type keyword
//     `process`, IEEE 1800-2023 6.8), found via TaskFunc::getVariables()
//     (inherited by Task) or a wrapping implicit Begin's getVariables(),
//     a dynamic array of the built-in process class.
//   - the task body has exactly FIVE top-level statements, in order:
//     1. a ForeachStmt over "job"/"i" whose getStmt() is a ForkStmt with
//        getJoinType() == vpiJoinNone (the self()+suspend() loop).
//     2. a ForeachStmt over "job"/"i" whose getStmt() is a WaitStmt with
//        a non-null getCondition() (the null-check loop).
//     3. a ForeachStmt over "job"/"i" whose getStmt() is a FuncCall
//        named "resume" (the resume loop -- unique to this file).
//     4. a TaskCall named "await" ("job[1].await();").
//     5. a ForeachStmt over "job"/"i" whose getStmt() is an IfStmt (plain
//        "if", vpiIf) with a non-null getCondition() and whose own
//        getStmt() is a FuncCall named "kill".
//     resume and kill are void functions and await is a task of the
//     built-in process class (Sec 9.7); each call binds to that method.
//   - exactly one Initial process exists, whose body's single top-level
//     statement is a TaskCall named "test" with exactly one argument, a
//     Constant "8".
//
// Not checked:
//   - The exact shape of "job[k].suspend()"'s and "job[i].status !=
//     process::FINISHED"'s operands, or the fork branch's own internals
//     (the automatic "k" variable's scope, "process::self()"'s node
//     type) -- see the identical "Not checked" reasoning in
//     9.7--process_cls_self.sv and 9.7--process_cls_kill.sv: IEEE
//     1800-2023's built-in `process` class has no dedicated header/class
//     in this hldb build to confirm these shapes against.
//   - Runtime behavior (does each branch really suspend itself
//     immediately after capturing its handle, and does resume() really
//     wake it back up) -- HLC is an elaborator with no simulator,
//     so no execution ever happens for this
//     test to observe.

#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/fork_stmt.h>
#include <hldb/if_stmt.h>
#include <hldb/initial.h>
#include <hldb/instance.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/task_func.h>
#include <hldb/variable.h>
#include <hldb/wait_stmt.h>

namespace hlc {
namespace {

std::vector<const hldb::Any *> TopLevelStatements(const hldb::Any *const bodyStmt) {
  std::vector<const hldb::Any *> stmts;
  if (const hldb::Begin *const begin = any_cast<hldb::Begin>(bodyStmt)) {
    if (begin->getStmts() != nullptr) {
      for (const hldb::Any *const stmt : *begin->getStmts()) stmts.emplace_back(stmt);
      return stmts;
    }
  }
  if (bodyStmt != nullptr) stmts.emplace_back(bodyStmt);
  return stmts;
}

const hldb::Variable *FindJobVariable(const hldb::TaskFunc *const taskFunc) {
  if (const hldb::Variable *const direct = hldb::findByName<hldb::Variable>("job", taskFunc->getVariables())) {
    return direct;
  }
  if (const hldb::Begin *const begin = any_cast<hldb::Begin>(taskFunc->getStmt())) {
    return hldb::findByName<hldb::Variable>("job", begin->getVariables());
  }
  return nullptr;
}

std::string_view NameOfVariableOrRef(const hldb::Any *const node) {
  if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(node)) return ref->getName();
  if (const hldb::Variable *const var = any_cast<hldb::Variable>(node)) return var->getName();
  return {};
}

}  // namespace

class ProcessClsSuspendResumeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9.7--process_cls_suspend_resume.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProcessClsSuspendResumeTest, ModuleExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
}

TEST_F(ProcessClsSuspendResumeTest, TaskTestIsAutomaticWithOneInputPortN) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  ASSERT_NE(top->getTaskFuncs(), nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr);
  EXPECT_TRUE(test->getAutomatic());

  ASSERT_NE(test->getIODecls(), nullptr);
  ASSERT_EQ(test->getIODecls()->size(), 1u);
  const hldb::IODecl *const portN = test->getIODecls()->front();
  ASSERT_NE(portN, nullptr);
  EXPECT_EQ(portN->getName(), "N");
  EXPECT_EQ(portN->getDirection(), vpiInput);
}

TEST_F(ProcessClsSuspendResumeTest, JobIsAProcessClassVariable) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr);

  const hldb::Variable *const job = FindJobVariable(test);
  ASSERT_NE(job, nullptr) << "'process job[]' uses the built-in class-type keyword 'process' (IEEE 1800-2023 6.8)";

  // 'process job[]' is a dynamic array (Sec 7.5) whose elements are handles of the built-in class process
  // (Sec 9.7).
  const hldb::ArrayTypespec *const arrayType = hldb::getTypespec<hldb::ArrayTypespec>(job);
  ASSERT_NE(arrayType, nullptr) << "'process job[]' is an array";
  EXPECT_EQ(arrayType->getArrayType(), vpiDynamicArray);
  ASSERT_NE(arrayType->getElemTypespec(), nullptr);
  const hldb::Any *const elemType = arrayType->getElemTypespec()->getActual();
  ASSERT_NE(elemType, nullptr) << "the element type 'process' must bind";
  ASSERT_EQ(elemType->getAnyType(), hldb::AnyType::ClassTypespec);
  const hldb::ClassDefn *const processClass = static_cast<const hldb::ClassTypespec *>(elemType)->getClassDefn();
  ASSERT_NE(processClass, nullptr);
  EXPECT_EQ(hldb::getDefName(processClass), std::string_view("process"));
}

TEST_F(ProcessClsSuspendResumeTest, FiveTopLevelStatementsForkWaitResumeAwaitConditionalKill) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr);

  const std::vector<const hldb::Any *> stmts = TopLevelStatements(test->getStmt());
  ASSERT_EQ(stmts.size(), 5u) << "fork/join_none loop, wait loop, resume loop, 'await()', and "
                                 "conditional-kill loop are exactly five top-level statements";

  const hldb::ForeachStmt *const forkForeach = any_cast<hldb::ForeachStmt>(stmts.at(0));
  ASSERT_NE(forkForeach, nullptr);
  const hldb::ForkStmt *const fork = any_cast<hldb::ForkStmt>(forkForeach->getStmt());
  ASSERT_NE(fork, nullptr);
  EXPECT_EQ(fork->getJoinType(), vpiJoinNone);

  const hldb::ForeachStmt *const waitForeach = any_cast<hldb::ForeachStmt>(stmts.at(1));
  ASSERT_NE(waitForeach, nullptr);
  const hldb::WaitStmt *const wait = any_cast<hldb::WaitStmt>(waitForeach->getStmt());
  ASSERT_NE(wait, nullptr);
  EXPECT_NE(wait->getCondition(), nullptr);

  const hldb::ForeachStmt *const resumeForeach = any_cast<hldb::ForeachStmt>(stmts.at(2));
  ASSERT_NE(resumeForeach, nullptr) << "the 'foreach(job[i]) job[i].resume();' loop must be a ForeachStmt";
  EXPECT_EQ(NameOfVariableOrRef(resumeForeach->getVariable()), "job");
  // Sec 9.7: 'function void resume();' and 'task await();' of the built-in process class.
  const hldb::FuncCall *const resume = any_cast<hldb::FuncCall>(resumeForeach->getStmt());
  ASSERT_NE(resume, nullptr) << "'job[i].resume();' calls the void function resume";
  EXPECT_EQ(resume->getName(), std::string_view("resume"));
  ASSERT_NE(resume->getTaskFunc(), nullptr) << "resume must bind to the built-in process class's method";
  EXPECT_EQ(hldb::getDefName(resume->getTaskFunc()->getParent()), std::string_view("process"));

  const hldb::TaskCall *const await = any_cast<hldb::TaskCall>(stmts.at(3));
  ASSERT_NE(await, nullptr) << "'job[1].await();' must produce a TaskCall";
  EXPECT_EQ(await->getName(), std::string_view("await"));
  ASSERT_NE(await->getTaskFunc(), nullptr) << "await must bind to the built-in process class's method";
  EXPECT_EQ(hldb::getDefName(await->getTaskFunc()->getParent()), std::string_view("process"));

  const hldb::ForeachStmt *const killForeach = any_cast<hldb::ForeachStmt>(stmts.at(4));
  ASSERT_NE(killForeach, nullptr);
  const hldb::IfStmt *const ifStmt = any_cast<hldb::IfStmt>(killForeach->getStmt());
  ASSERT_NE(ifStmt, nullptr);
  EXPECT_NE(ifStmt->getCondition(), nullptr);
  const hldb::FuncCall *const kill = any_cast<hldb::FuncCall>(ifStmt->getStmt());
  ASSERT_NE(kill, nullptr) << "'job[i].kill();' calls the void function kill";
  EXPECT_EQ(kill->getName(), std::string_view("kill"));
  ASSERT_NE(kill->getTaskFunc(), nullptr) << "kill must bind to the built-in process class's method";
  EXPECT_EQ(hldb::getDefName(kill->getTaskFunc()->getParent()), std::string_view("process"));
}

TEST_F(ProcessClsSuspendResumeTest, InitialCallsTestWithArgumentEight) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);

  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);

  const std::vector<const hldb::Any *> stmts = TopLevelStatements(init->getStmt());
  ASSERT_EQ(stmts.size(), 1u);

  // 'test' is a module task, not a class method (8.2), so the call is a plain TaskCall.
  const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(stmts.front());
  ASSERT_NE(call, nullptr) << "'test(8);' must produce a TaskCall";
  EXPECT_EQ(call->getName(), std::string_view("test"));
  ASSERT_NE(call->getTaskFunc(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Task>("test", top->getTaskFuncs()));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg0 = call->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const arg = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getDecompile(), "8");
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
