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

// Source under test: tests/Google/chapter-9/9.7--process_cls_self.sv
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
//   					$display("process %d", k);
//   				end
//   			join_none
//   	endtask
//
//   	initial begin
//   		test(8);
//   	end
//
//   endmodule
//
// IEEE 1800-2023 clause tested: 9.7 "Process class", the `self()` static
// method: each forked branch calls `process::self()` to capture its own
// process handle into a per-iteration dynamic array element. This is the
// simplest of the four 9.7 files in this chapter (no wait/await/kill --
// see 9.7--process_cls_await.sv / _kill.sv / _suspend_resume.sv for
// those).
//
// Checked:
//   - module process_tb exists.
//   - a task named "test" exists on the module, found as a Task (which
//     extends TaskFunc directly, vpiTask) via Instance::getTaskFuncs()
//     (a TaskFuncCollection specifically typed for TaskFunc-family
//     objects, inherited since Module extends Instance) -- NOT via
//     TaskDecl/Instance::getTaskFuncDecls(), which models class-method
//     prototypes (its fields getVirtual()/getPure()/getClassDefn() are
//     class-method-specific) and does not apply to a plain module-level
//     task. getAutomatic() == true confirms the `automatic` lifetime
//     keyword.
//   - the task has exactly one IODecl, named "N", with getDirection() ==
//     vpiInput (SystemVerilog's default port direction when none is
//     given, IEEE 1800-2023 13.3).
//   - "process job[]" is declared with the built-in class-type keyword
//     `process` (IEEE 1800-2023 6.8's class_type production), so it must
//     be classified as hldb::Variable; it is found via
//     TaskFunc::getVariables() (inherited by Task) OR, if the task body
//     is itself wrapped in an implicit Begin, via that Begin's
//     getVariables() -- both locations are checked since no header
//     documents which one HLC actually uses for a task with no explicit
//     "begin...end".
//   - "job" is a dynamic array of the built-in process class.
//   - the fork branch assigns "process::self()" to "job[k]": a FuncCall
//     bound to the static method self of the built-in process class
//     (Sec 9.7), qualified by the class name.
//   - the task body's first top-level statement is a ForeachStmt whose
//     getVariable() names "job" and whose single getLoopVars() entry
//     names "i" (checked as either a RefObj or a freshly-declared
//     Variable, since the loop index's own representation is not
//     documented either).
//   - that ForeachStmt's getStmt() is a ForkStmt with getJoinType() ==
//     vpiJoinNone.
//   - exactly one Initial process exists, whose body's single top-level
//     statement is a TaskCall named "test" with exactly one argument, a
//     Constant "8".
//
// Not checked:
//   - The rest of the fork branch's internals: where the "automatic int
//     k = i;" variable is scoped (the ForkStmt's own Scope::getVariables()
//     vs. an implicit inner Begin), the bit-select shape of "job[k]" as an
//     Assignment lhs, and the "$display(...)" call's arguments. IEEE
//     1800-2023 9.7 only defines process-class semantics, not a VPI
//     object shape for it, and confirming HLC's internal representation
//     here would require either the hldb code-generator's model/*.yaml
//     sources (not present in this repo) or the compiler's own log
//     output -- both out of scope for this task.
//   - Runtime behavior (does each forked branch really capture its own
//     process handle) -- HLC is an elaborator with no simulator,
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
#include <hldb/initial.h>
#include <hldb/instance.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/assignment.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/task_func.h>
#include <hldb/variable.h>

namespace hlc {
namespace {

// Returns "bodyStmt" flattened to its top-level statement list: if
// "bodyStmt" is itself a Begin, its contained statements; otherwise the
// single "bodyStmt" itself. Used because it is not confirmed whether a
// task/initial body with no explicit "begin...end" but several top-level
// statements binds an implicit Begin, so both shapes are handled.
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

class ProcessClsSelfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9.7--process_cls_self.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProcessClsSelfTest, ModuleExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
}

TEST_F(ProcessClsSelfTest, TaskTestIsAutomaticWithOneInputPortN) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  ASSERT_NE(top->getTaskFuncs(), nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr) << "'task automatic test (int N);' must produce a Task named 'test'";
  EXPECT_TRUE(test->getAutomatic()) << "'task automatic' must set TaskFunc::getAutomatic()";

  ASSERT_NE(test->getIODecls(), nullptr);
  ASSERT_EQ(test->getIODecls()->size(), 1u) << "'(int N)' declares exactly one port";
  const hldb::IODecl *const portN = test->getIODecls()->front();
  ASSERT_NE(portN, nullptr);
  EXPECT_EQ(portN->getName(), "N");
  EXPECT_EQ(portN->getDirection(), vpiInput) << "unspecified task port direction defaults to input (13.3)";
}

TEST_F(ProcessClsSelfTest, JobIsAProcessClassVariable) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr);

  const hldb::Variable *const job = FindJobVariable(test);
  ASSERT_NE(job, nullptr) << "'process job[]' uses the built-in class-type keyword 'process' (IEEE 1800-2023 6.8), "
                             "so it must be classified as hldb::Variable";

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

TEST_F(ProcessClsSelfTest, FirstStatementIsForeachOverJobWithForkJoinNone) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr);

  const std::vector<const hldb::Any *> stmts = TopLevelStatements(test->getStmt());
  ASSERT_FALSE(stmts.empty()) << "the task body must contain at least the 'foreach(job[i]) fork ... join_none' loop";

  const hldb::ForeachStmt *const foreach = any_cast<hldb::ForeachStmt>(stmts.front());
  ASSERT_NE(foreach, nullptr) << "'foreach(job[i]) ...' must produce a ForeachStmt";
  EXPECT_EQ(NameOfVariableOrRef(foreach->getVariable()), "job");

  ASSERT_NE(foreach->getLoopVars(), nullptr);
  ASSERT_EQ(foreach->getLoopVars()->size(), 1u) << "'job[i]' has exactly one loop index";
  EXPECT_EQ(NameOfVariableOrRef(foreach->getLoopVars()->front()), "i");

  const hldb::ForkStmt *const fork = any_cast<hldb::ForkStmt>(foreach->getStmt());
  ASSERT_NE(fork, nullptr) << "the foreach body 'fork ... join_none' must produce a ForkStmt";
  EXPECT_EQ(fork->getJoinType(), vpiJoinNone);
}

// Line 23: 'job[k] = process::self();' -- 'static function process self();' of the built-in process class
// (Sec 9.7), called through the class scope.
TEST_F(ProcessClsSelfTest, ForkBranchAssignsProcessSelf) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const test = hldb::findByName<hldb::Task>("test", top->getTaskFuncs());
  ASSERT_NE(test, nullptr);
  const std::vector<const hldb::Any *> stmts = TopLevelStatements(test->getStmt());
  ASSERT_FALSE(stmts.empty());
  const hldb::ForeachStmt *const foreach = any_cast<hldb::ForeachStmt>(stmts.front());
  ASSERT_NE(foreach, nullptr);
  const hldb::ForkStmt *const fork = any_cast<hldb::ForkStmt>(foreach->getStmt());
  ASSERT_NE(fork, nullptr);
  ASSERT_NE(fork->getStmts(), nullptr);
  ASSERT_EQ(fork->getStmts()->size(), 1u) << "the fork has one branch, 'begin ... end'";

  const std::vector<const hldb::Any *> branch = TopLevelStatements(fork->getStmts()->front());
  ASSERT_EQ(branch.size(), 2u) << "'job[k] = process::self();' and '$display(...)'";
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(branch.front());
  ASSERT_NE(assignment, nullptr);
  const hldb::FuncCall *const self = any_cast<hldb::FuncCall>(assignment->getRhs());
  ASSERT_NE(self, nullptr) << "'process::self()' is a function call";
  EXPECT_EQ(self->getName(), std::string_view("self"));
  ASSERT_NE(self->getTaskFunc(), nullptr) << "self must bind to the built-in process class's method";
  EXPECT_EQ(self->getTaskFunc()->getAnyType(), hldb::AnyType::Function);
  EXPECT_EQ(hldb::getDefName(self->getTaskFunc()->getParent()), std::string_view("process"));

  const hldb::RefTypespec *const qualifier = self->getNameQualifier<hldb::RefTypespec>();
  ASSERT_NE(qualifier, nullptr) << "'process::' qualifies the call";
  ASSERT_NE(qualifier->getActual(), nullptr);
  ASSERT_EQ(qualifier->getActual()->getAnyType(), hldb::AnyType::ClassTypespec);
  EXPECT_EQ(static_cast<const hldb::ClassTypespec *>(qualifier->getActual())->getClassDefn(),
            self->getTaskFunc()->getParent());
}

TEST_F(ProcessClsSelfTest, InitialCallsTestWithArgumentEight) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("process_tb", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);

  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);

  const std::vector<const hldb::Any *> stmts = TopLevelStatements(init->getStmt());
  ASSERT_EQ(stmts.size(), 1u) << "'initial begin test(8); end' has exactly one statement";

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
