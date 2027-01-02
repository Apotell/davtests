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

// Tests for 13.3.1--task-automatic.sv (tags: 13.3.1)
//   module top();
//     task automatic mytask;
//       int a = 0;
//       a++;
//       $display(":assert:(%d == 1)", a);
//     endtask
//     initial begin
//       mytask;
//       mytask;
//       mytask;
//       mytask;
//     end
//   endmodule
//
// What to check and why (IEEE 1800-2023 13.3.1 "Static and automatic
// tasks", p.339, checked before any test code was written):
//   "Tasks can be defined to use automatic storage... Explicitly
//   declared using the optional automatic keyword as part of the task
//   declaration... All items declared inside automatic tasks are
//   allocated dynamically for each invocation." The task's own
//   lifetime should therefore be recorded as automatic.
//
//   IEEE 1800-2023 37.12 (Scope), Note 5: "If the number of statements
//   is greater than 1, the vpiStmt relation shall return an unnamed
//   begin that contains the statements of the task or function." A
//   declaration such as "int a = 0;" is not a statement: "a" belongs
//   to the task's own scope (getVariables() on the Task), and the
//   unnamed begin holds only the statements "a++;" and $display.
//
//   Also (IEEE 1800-2023 6.8): "int" is a non-net data type, so "a"
//   must be a Variable, never a Net.
//
// What is checked:
//   - module top has exactly 1 TaskFunc, a Task named "mytask", with
//     no IODecls (no formal arguments)
//   - mytask's own lifetime SHOULD be automatic per the explicit
//     "automatic" keyword (getAutomatic() == true)
//   - mytask's own scope has exactly 1 Variable "a" (initial value
//     Constant "0"); its body is an unnamed Begin with no variables of
//     its own, whose getStmts() has exactly 2 entries: an
//     Operation(vpiPostIncOp) on RefObj "a" ("a++;"), and a SysTaskCall
//     "$display" with 2 arguments (Constant "\":assert:(%d == 1)\"" and
//     RefObj "a", both resolving to the Variable)
//   - the initial process's body is a Begin with exactly 4 statements,
//     each a TaskCall "mytask" (a task enable written without
//     parentheses, 13.5: getIsProperty() true, no arguments) resolving
//     (getTaskFunc<hldb::Task>()) to the task -- matching the
//     bare-task-enable shape in 13.3--task.cpp
//   - no continuous assignments exist in the module
//
// What is NOT checked and why:
//   - the runtime per-invocation re-initialization behavior of
//     automatic storage (that each of the 4 calls sees "a" freshly
//     re-declared as 0) is a simulation-time concept, not a static/
//     structural compile-time property

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class TaskAutomaticTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "13.3.1--task-automatic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Task *getMytask() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getTaskFuncs() == nullptr || top->getTaskFuncs()->empty()) return nullptr;
    return any_cast<hldb::Task>(top->getTaskFuncs()->at(0));
  }

  static void checkLifetime(const hldb::TaskFuncCollection *subroutines, bool automatic) {
    ASSERT_NE(subroutines, nullptr);
    const hldb::Task *const task = hldb::findByName<hldb::Task>("t", subroutines);
    ASSERT_NE(task, nullptr);
    EXPECT_EQ(task->getAutomatic(), automatic) << "task";
    const hldb::Function *const function = hldb::findByName<hldb::Function>("f", subroutines);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->getAutomatic(), automatic) << "function";
  }

  static void checkVariable(std::string_view module, std::string_view name, bool automatic) {
    const hldb::Module *const object = hldb::findByDefName<hldb::Module>(module, m_design->getAllModules());
    ASSERT_NE(object, nullptr);
    ASSERT_NE(object->getTaskFuncs(), nullptr);
    for (const hldb::TaskFunc *const subroutine : *object->getTaskFuncs()) {
      const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, subroutine->getVariables());
      ASSERT_NE(variable, nullptr) << subroutine->getName();
      EXPECT_EQ(variable->getAutomatic(), automatic) << subroutine->getName();
    }
  }
};

TEST_F(TaskAutomaticTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(TaskAutomaticTest, MytaskExistsWithNoIODecls) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTaskFuncs(), nullptr);
  ASSERT_EQ(top->getTaskFuncs()->size(), 1u);
  const hldb::Task *const mytask = getMytask();
  ASSERT_NE(mytask, nullptr);
  EXPECT_EQ(mytask->getName(), "mytask");
  EXPECT_TRUE(mytask->getIODecls() == nullptr || mytask->getIODecls()->empty());
}

TEST_F(TaskAutomaticTest, MytaskLifetimeIsAutomatic) {
  const hldb::Task *const mytask = getMytask();
  ASSERT_NE(mytask, nullptr);
  EXPECT_TRUE(mytask->getAutomatic()) << "'task automatic mytask;' should record automatic lifetime, per 13.3.1";
}

TEST_F(TaskAutomaticTest, TaskScopeHasVariableAInitializedToZero) {
  const hldb::Task *const mytask = getMytask();
  ASSERT_NE(mytask, nullptr);
  ASSERT_NE(mytask->getVariables(), nullptr) << "'int a = 0;' is declared in the task's own scope";
  ASSERT_EQ(mytask->getVariables()->size(), 1u);
  const hldb::Begin *const body = mytask->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "task body should be a Begin";
  EXPECT_TRUE((body->getVariables() == nullptr) || body->getVariables()->empty())
      << "37.12, Note 5: the implicit begin holds statements only";
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", mytask->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::Constant *const init = a->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(init->getDecompile(), "0");
}

TEST_F(TaskAutomaticTest, BodyHasTwoStatementsIncrementDisplay) {
  const hldb::Task *const mytask = getMytask();
  ASSERT_NE(mytask, nullptr);
  const hldb::Begin *const body = mytask->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u)
      << "37.12, Note 5: the implicit begin holds the statements only, not the 'int a = 0;' declaration";

  const hldb::Operation *const inc = any_cast<hldb::Operation>(body->getStmts()->at(0));
  ASSERT_NE(inc, nullptr) << "'a++;' should be a standalone post-increment Operation statement";
  EXPECT_EQ(inc->getOpType(), vpiPostIncOp);
  ASSERT_NE(inc->getOperands(), nullptr);
  ASSERT_EQ(inc->getOperands()->size(), 1u);
  const hldb::RefObj *const incOperand = any_cast<hldb::RefObj>(inc->getOperands()->at(0));
  ASSERT_NE(incOperand, nullptr);
  EXPECT_EQ(incOperand->getName(), "a");

  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(body->getStmts()->at(1));
  ASSERT_NE(display, nullptr);
  EXPECT_EQ(display->getName(), "$display");
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::NamedArgument *const arg0 = display->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const fmt = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(fmt, nullptr);
  EXPECT_EQ(fmt->getDecompile(), "\":assert:(%d == 1)\"");
  const hldb::NamedArgument *const arg1 = display->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::RefObj *const aArg = arg1->getHighConn<hldb::RefObj>();
  ASSERT_NE(aArg, nullptr);
  EXPECT_EQ(aArg->getName(), "a");
  EXPECT_NE(aArg->getActual<hldb::Variable>(), nullptr);
}

// ---------------------------------------------------------------------------
// initial begin mytask; mytask; mytask; mytask; end
// ---------------------------------------------------------------------------
TEST_F(TaskAutomaticTest, InitialBodyCallsMytaskFourTimes) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::Begin *const body = initial->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "initial body should be a Begin (explicit begin-end in source)";
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 4u);
  for (uint32_t idx = 0; idx < 4u; ++idx) {
    // A module-level task is not a method (8.2): a plain TaskCall.
    const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(body->getStmts()->at(idx));
    ASSERT_NE(call, nullptr) << "bare 'mytask;' is a task enable (13.5): a TaskCall";
    EXPECT_EQ(call->getName(), std::string_view("mytask"));
    EXPECT_TRUE(call->getIsProperty()) << "'mytask;' is written without parentheses";
    EXPECT_EQ(call->getTaskFunc<hldb::Task>(), getMytask());
    EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty());
  }
}

TEST_F(TaskAutomaticTest, NoContinuousAssigns) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getContAssigns() == nullptr || top->getContAssigns()->empty());
}

// Sec 13.3.1, 13.4.2: in a module, interface, package or program, tasks and functions default to static.
TEST_F(TaskAutomaticTest, SubroutinesAreStaticByDefault) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("static_module", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  checkLifetime(module->getTaskFuncs(), false);
  const hldb::Interface *const bus =
      hldb::findByDefName<hldb::Interface>("static_interface", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  checkLifetime(bus->getTaskFuncs(), false);
  const hldb::Package *const package = hldb::findByDefName<hldb::Package>("static_package", m_design->getAllPackages());
  ASSERT_NE(package, nullptr);
  checkLifetime(package->getTaskFuncs(), false);
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("static_program", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr);
  checkLifetime(program->getTaskFuncs(), false);
}

// Sec 13.3.1, 13.4.2: in an automatic module, interface, package or program, they are automatic.
TEST_F(TaskAutomaticTest, SubroutinesTakeTheLifetimeOfAnAutomaticScope) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("automatic_module", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  checkLifetime(module->getTaskFuncs(), true);
  const hldb::Interface *const bus =
      hldb::findByDefName<hldb::Interface>("automatic_interface", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  checkLifetime(bus->getTaskFuncs(), true);
  const hldb::Package *const package =
      hldb::findByDefName<hldb::Package>("automatic_package", m_design->getAllPackages());
  ASSERT_NE(package, nullptr);
  checkLifetime(package->getTaskFuncs(), true);
  const hldb::Program *const program =
      hldb::findByDefName<hldb::Program>("automatic_program", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr);
  checkLifetime(program->getTaskFuncs(), true);
}

// Sec 13.3.1, 13.4.2: tasks and functions of a class are always automatic.
TEST_F(TaskAutomaticTest, ClassMethodsAreAutomatic) {
  const hldb::ClassDefn *const object =
      hldb::findByDefName<hldb::ClassDefn>("automatic_class", m_unit->getClassDefns());
  ASSERT_NE(object, nullptr);
  checkLifetime(object->getMethods(), true);
}

// Sec 13.3.1, 13.4.2: a static subroutine can have automatic variables.
TEST_F(TaskAutomaticTest, StaticSubroutineCanHaveAnAutomaticVariable) {
  checkVariable("static_module", "a", false);
  checkVariable("static_module", "b", true);
}

// Sec 13.3.1, 13.4.2: an automatic subroutine can have static variables.
TEST_F(TaskAutomaticTest, AutomaticSubroutineCanHaveAStaticVariable) {
  checkVariable("automatic_module", "a", true);
  checkVariable("automatic_module", "b", false);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
