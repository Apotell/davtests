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

// Source under test: tests/Google/chapter-8/8.23--scope_resolution.sv
//
//   module class_tb ();
//     class test_cls;
//       static int id = 0;
//       static function int next_id();
//         ++id;
//         next_id = id;
//       endfunction
//     endclass
//
//     initial begin
//       $display(test_cls::next_id());
//       $display(test_cls::next_id());
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.23 "Class scope resolution operator ::": the class
// scope resolution operator applied to a class name gives access to the
// class's static members, here the static method next_id (Sec 8.10), from
// outside the class and without any object handle. Sec 8.9 (static
// properties), Sec 13.4.1 (a function's implicit return variable).
//
// Checked:
//   - Module class_tb declares exactly one class, test_cls, and no variable:
//     no object of test_cls is ever created.
//   - test_cls has exactly one property, id: static (Sec 8.9: shared by all
//     objects), type int, initializer 0, public (Sec 8.18).
//   - test_cls has exactly one method, the function next_id (Sec 8.10): a
//     class method, public, returning int, with no argument, declaring its
//     implicit return variable next_id (Sec 13.4.1).
//   - next_id's body: "++id;" (vpiPreIncOp on the static property id) and
//     "next_id = id;" (the return variable assigned from id).
//   - The initial block holds two "$display(test_cls::next_id());" calls.
//     Each argument is a call of the function next_id, written with
//     parentheses and without arguments, qualified by the class scope test_cls
//     (Sec 8.23): the name qualifier resolves to the class test_cls, and the
//     call resolves to test_cls's next_id.
//   - The file is legal: it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ClassScopeResolutionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.23--scope_resolution.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getTestCls() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("test_cls", top->getClassDefns());
  }

  static const hldb::Variable *getId() {
    const hldb::ClassDefn *const cls = getTestCls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("id", cls->getVariables());
  }

  static const hldb::Function *getNextId() {
    const hldb::ClassDefn *const cls = getTestCls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Function>("next_id", cls->getMethods());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return process->getStmt<hldb::Begin>();
    }
    return nullptr;
  }

  // Checks that stmt[index] of the initial block is
  // "$display(test_cls::next_id());".
  static void expectDisplayOfScopedNextIdCall(size_t index) {
    const hldb::Begin *const begin = getInitialBegin();
    ASSERT_NE(begin, nullptr);
    ASSERT_NE(begin->getStmts(), nullptr);
    ASSERT_GT(begin->getStmts()->size(), index);
    const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(index));
    ASSERT_NE(display, nullptr) << "stmt[" << index << "] is a $display call";
    EXPECT_EQ(display->getName(), std::string_view("$display"));
    ASSERT_NE(display->getArguments(), nullptr);
    ASSERT_EQ(display->getArguments()->size(), 1u);

    const hldb::Any *const arg = display->getArguments()->at(0)->getHighConn();
    ASSERT_NE(arg, nullptr);
    ASSERT_EQ(arg->getAnyType(), hldb::AnyType::FuncCall)
        << "Sec 8.23: 'test_cls::next_id()' calls a static method through the class, not through an object";
    const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(arg);
    EXPECT_EQ(call->getName(), std::string_view("next_id"));
    EXPECT_FALSE(call->getIsProperty()) << "'next_id()' is written with parentheses";
    EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty()) << "no argument is written";

    ASSERT_NE(call->getNameQualifier(), nullptr) << "Sec 8.23: the call is qualified by the class scope 'test_cls::'";
    const hldb::ClassTypespec *const scope = hldb::getActual<hldb::ClassTypespec>(call->getNameQualifier());
    ASSERT_NE(scope, nullptr) << "Sec 8.23: 'test_cls' in 'test_cls::' names a class";
    EXPECT_EQ(scope->getClassDefn(), getTestCls());

    ASSERT_NE(getNextId(), nullptr);
    EXPECT_EQ(call->getTaskFunc(), getNextId()) << "Sec 8.23: 'test_cls::next_id' is test_cls's static method";
  }
};

// --- module ------------------------------------------------------------------

TEST_F(ClassScopeResolutionTest, ModuleDeclaresOnlyClassTestCls) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getClassDefns(), nullptr);
  EXPECT_EQ(top->getClassDefns()->size(), 1u);
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_TRUE((top->getVariables() == nullptr) || top->getVariables()->empty())
      << "class_tb declares no variable: next_id is called without any object handle";
}

// --- static property id ------------------------------------------------------------

TEST_F(ClassScopeResolutionTest, ClassHasOnePropertyId) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u);
  EXPECT_NE(getId(), nullptr);
}

TEST_F(ClassScopeResolutionTest, PropertyIdIsStatic) {
  const hldb::Variable *const id = getId();
  ASSERT_NE(id, nullptr);
  EXPECT_FALSE(id->getAutomatic()) << "Sec 8.9: 'static int id' is shared by all objects of test_cls";
  EXPECT_EQ(id->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier is written";
  EXPECT_FALSE(id->getConstantVariable()) << "Sec 8.19: 'const' is not written";
}

TEST_F(ClassScopeResolutionTest, PropertyIdIsIntInitializedToZero) {
  const hldb::Variable *const id = getId();
  ASSERT_NE(id, nullptr);
  ASSERT_NE(id->getTypespec(), nullptr);
  const hldb::IntTypespec *const type = id->getTypespec()->getActual<hldb::IntTypespec>();
  ASSERT_NE(type, nullptr) << "'id' is declared int";
  EXPECT_TRUE(hldb::getSigned(type)) << "Sec 6.11: int is signed";
  const hldb::Constant *const init = id->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "'static int id = 0;' has an initializer";
  EXPECT_EQ(init->getDecompile(), std::string_view("0"));
}

// --- static method next_id -----------------------------------------------------------

TEST_F(ClassScopeResolutionTest, ClassHasOneMethodNextId) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getMethods(), nullptr);
  EXPECT_EQ(cls->getMethods()->size(), 1u);
  const hldb::Function *const fn = getNextId();
  ASSERT_NE(fn, nullptr) << "'static function int next_id();' is a function of test_cls";
  EXPECT_TRUE(fn->getMethod()) << "Sec 8.10: 'next_id' is declared in the class body";
  EXPECT_EQ(fn->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier is written";
  EXPECT_TRUE(fn->getAutomatic()) << "Sec 8.10: a static method has automatic lifetime, like every class method";
  EXPECT_TRUE((fn->getIODecls() == nullptr) || fn->getIODecls()->empty()) << "'next_id()' has no argument";
}

TEST_F(ClassScopeResolutionTest, NextIdReturnsInt) {
  const hldb::Function *const fn = getNextId();
  ASSERT_NE(fn, nullptr);
  ASSERT_NE(fn->getReturn(), nullptr);
  const hldb::IntTypespec *const ret = fn->getReturn()->getActual<hldb::IntTypespec>();
  ASSERT_NE(ret, nullptr) << "'function int next_id()' returns int";
  EXPECT_TRUE(hldb::getSigned(ret));
}

TEST_F(ClassScopeResolutionTest, NextIdDeclaresImplicitReturnVariable) {
  const hldb::Function *const fn = getNextId();
  ASSERT_NE(fn, nullptr);
  const hldb::Variable *const retVar = hldb::findByName<hldb::Variable>("next_id", fn->getVariables());
  ASSERT_NE(retVar, nullptr) << "Sec 13.4.1: a nonvoid function declares a variable named after itself";
  ASSERT_NE(retVar->getTypespec(), nullptr);
  EXPECT_NE(retVar->getTypespec()->getActual<hldb::IntTypespec>(), nullptr)
      << "Sec 13.4.1: the return variable has the function's return type";
}

TEST_F(ClassScopeResolutionTest, NextIdBodyIncrementsIdAndReturnsIt) {
  const hldb::Function *const fn = getNextId();
  ASSERT_NE(fn, nullptr);
  const hldb::Begin *const body = fn->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "the body of next_id holds two statements";
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);

  const hldb::Operation *const inc = any_cast<hldb::Operation>(body->getStmts()->at(0));
  ASSERT_NE(inc, nullptr) << "stmt[0] is '++id;'";
  EXPECT_EQ(inc->getOpType(), vpiPreIncOp);
  ASSERT_NE(inc->getOperands(), nullptr);
  ASSERT_EQ(inc->getOperands()->size(), 1u);
  const hldb::RefObj *const incId = any_cast<hldb::RefObj>(inc->getOperands()->at(0));
  ASSERT_NE(incId, nullptr);
  EXPECT_EQ(incId->getActual(), getId()) << "'id' in a static method is the static property";

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(body->getStmts()->at(1));
  ASSERT_NE(assign, nullptr) << "stmt[1] is 'next_id = id;'";
  EXPECT_TRUE(assign->getBlocking());
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), hldb::findByName<hldb::Variable>("next_id", fn->getVariables()))
      << "Sec 13.4.1: assigning to the function's name assigns its return variable";
  const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getActual(), getId());
}

// --- initial block: two "$display(test_cls::next_id());" -------------------------------

TEST_F(ClassScopeResolutionTest, InitialBlockHasTwoStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 2u);
}

TEST_F(ClassScopeResolutionTest, FirstStmtCallsNextIdThroughClassScope) { expectDisplayOfScopedNextIdCall(0); }

TEST_F(ClassScopeResolutionTest, SecondStmtCallsNextIdThroughClassScope) { expectDisplayOfScopedNextIdCall(1); }

// --- diagnostics -------------------------------------------------------------------

TEST_F(ClassScopeResolutionTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
