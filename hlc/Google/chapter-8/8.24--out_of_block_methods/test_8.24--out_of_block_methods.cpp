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

// Source under test: tests/Google/chapter-8/8.24--out_of_block_methods.sv
//
//   module class_tb ();
//     class test_cls;
//       int a;
//       extern function void test_method(int val);
//     endclass
//
//     function void test_cls::test_method(int val);
//       $display("test_method");
//       a += val;
//     endfunction
//
//     test_cls test_obj;
//
//     initial begin
//       test_obj = new;
//
//       test_obj.a = 12;
//
//       $display(test_obj.a);
//
//       test_obj.test_method(9);
//
//       $display(test_obj.a);
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.24 "Out-of-block declarations": a method declared in
// the class with the "extern" qualifier is a prototype; its body is written
// outside the class, its name qualified with the class name and the class
// scope resolution operator ("test_cls::test_method"). The out-of-block
// declaration must match the prototype's signature exactly. VPI (Sec 37.29,
// class definition) gives a class its method prototypes (task/func decls,
// vpiAccessType vpiExternAcc for an extern one) and its methods; a prototype
// links to its body through vpiTaskFunc.
//
// Checked:
//   - Module class_tb declares exactly one class, test_cls, and the variable
//     test_obj typed test_cls. The out-of-block body is a method of test_cls,
//     not a function of the module.
//   - test_cls has exactly one property, a (int, no initializer, public,
//     not static).
//   - test_cls has exactly one method prototype, test_method: a function
//     prototype, a class method, extern (vpiExternAcc), not virtual, not
//     pure, public, returning void, with one input argument val of type int.
//   - test_cls has exactly one method body, test_method: a function, a class
//     method, automatic (Sec 8.6), not virtual, returning void, with one
//     input argument val of type int, owned by test_cls.
//   - The prototype's body is that out-of-block declaration.
//   - The body: "$display("test_method");" then "a += val;", where a is the
//     property of test_cls (the body is in the class scope, Sec 8.24) and
//     val the body's own argument.
//   - The initial block's five statements in order; "test_obj.test_method(9)"
//     calls the out-of-block body through the object handle test_obj.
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
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_task_call.h>
#include <hldb/task_func_decl.h>
#include <hldb/variable.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ClassOutOfBlockMethodsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.24--out_of_block_methods.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getTestCls() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("test_cls", top->getClassDefns());
  }

  static const hldb::Variable *getPropertyA() {
    const hldb::ClassDefn *const cls = getTestCls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("a", cls->getVariables());
  }

  static const hldb::FunctionDecl *getPrototype() {
    const hldb::ClassDefn *const cls = getTestCls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::FunctionDecl>("test_method", cls->getTaskFuncDecls());
  }

  static const hldb::Function *getBody() {
    const hldb::ClassDefn *const cls = getTestCls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Function>("test_method", cls->getMethods());
  }

  static const hldb::Variable *getTestObj() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("test_obj", top->getVariables());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return process->getStmt<hldb::Begin>();
    }
    return nullptr;
  }

  // Statement `index` of the initial block, or nullptr.
  static const hldb::Any *getInitialStmt(size_t index) {
    const hldb::Begin *const begin = getInitialBegin();
    if ((begin == nullptr) || (begin->getStmts() == nullptr) || (begin->getStmts()->size() <= index)) return nullptr;
    return begin->getStmts()->at(index);
  }

  // Checks that `arguments` is exactly "(int val)": one input argument val of
  // type int (Sec 13.3: the default direction is input).
  static void expectSingleIntInputVal(const hldb::IODeclCollection *arguments, std::string_view where) {
    ASSERT_NE(arguments, nullptr) << where << " declares one argument";
    ASSERT_EQ(arguments->size(), 1u) << where << " declares one argument";
    const hldb::IODecl *const val = arguments->at(0);
    EXPECT_EQ(val->getName(), std::string_view("val")) << where;
    EXPECT_EQ(val->getDirection(), vpiInput) << where << ": Sec 13.3: an argument with no direction is an input";
    ASSERT_NE(val->getTypespec(), nullptr) << where;
    EXPECT_NE(val->getTypespec()->getActual<hldb::IntTypespec>(), nullptr) << where << ": 'val' is declared int";
  }

  // Checks that `ref` is "test_obj.a": a path through the handle test_obj to
  // the property a.
  static void expectTestObjDotA(const hldb::RefObj *ref) {
    ASSERT_NE(ref, nullptr) << "'test_obj.a' is a reference";
    ASSERT_NE(ref->getPathElems(), nullptr);
    ASSERT_EQ(ref->getPathElems()->size(), 2u);
    const hldb::RefObj *const handle = any_cast<hldb::RefObj>(ref->getPathElems()->at(0));
    ASSERT_NE(handle, nullptr);
    EXPECT_EQ(handle->getName(), std::string_view("test_obj"));
    EXPECT_EQ(handle->getActual(), getTestObj());
    const hldb::RefObj *const member = any_cast<hldb::RefObj>(ref->getPathElems()->at(1));
    ASSERT_NE(member, nullptr);
    EXPECT_EQ(member->getName(), std::string_view("a"));
    ASSERT_NE(getPropertyA(), nullptr);
    EXPECT_EQ(member->getActual(), getPropertyA());
  }

  // Checks that initial-block stmt[index] is "$display(test_obj.a);".
  static void expectDisplayTestObjA(size_t index) {
    const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(getInitialStmt(index));
    ASSERT_NE(display, nullptr) << "stmt[" << index << "] is a $display call";
    EXPECT_EQ(display->getName(), std::string_view("$display"));
    ASSERT_NE(display->getArguments(), nullptr);
    ASSERT_EQ(display->getArguments()->size(), 1u);
    expectTestObjDotA(display->getArguments()->at(0)->getHighConn<hldb::RefObj>());
  }
};

// --- module ------------------------------------------------------------------

TEST_F(ClassOutOfBlockMethodsTest, ModuleDeclaresClassTestCls) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getClassDefns(), nullptr);
  EXPECT_EQ(top->getClassDefns()->size(), 1u);
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: test_cls has no extends clause";
}

TEST_F(ClassOutOfBlockMethodsTest, OutOfBlockBodyIsNotAModuleFunction) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(hldb::findByName<hldb::TaskFunc>("test_method", top->getTaskFuncs()), nullptr)
      << "Sec 8.24: 'function void test_cls::test_method' is a method of test_cls, not a function of class_tb";
}

TEST_F(ClassOutOfBlockMethodsTest, VariableTestObjIsTypedTestCls) {
  const hldb::Variable *const testObj = getTestObj();
  ASSERT_NE(testObj, nullptr);
  ASSERT_NE(testObj->getTypespec(), nullptr);
  const hldb::ClassTypespec *const ct = testObj->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(ct, nullptr) << "'test_cls test_obj;' declares a class handle";
  EXPECT_EQ(ct->getClassDefn(), getTestCls());
}

// --- property a ------------------------------------------------------------------

TEST_F(ClassOutOfBlockMethodsTest, ClassHasOnePropertyA) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u);
  const hldb::Variable *const a = getPropertyA();
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getTypespec(), nullptr);
  EXPECT_NE(a->getTypespec()->getActual<hldb::IntTypespec>(), nullptr) << "'a' is declared int";
  EXPECT_EQ(a->getExpr(), nullptr) << "'int a;' has no initializer";
  EXPECT_EQ(a->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier is written";
  EXPECT_TRUE(a->getAutomatic()) << "Sec 8.9: 'static' is not written, so 'a' is an instance property";
}

// --- extern prototype --------------------------------------------------------------

TEST_F(ClassOutOfBlockMethodsTest, ClassHasOneExternPrototype) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getTaskFuncDecls(), nullptr) << "Sec 8.24: 'extern function ...' declares a method prototype";
  EXPECT_EQ(cls->getTaskFuncDecls()->size(), 1u);
  const hldb::FunctionDecl *const prototype = getPrototype();
  ASSERT_NE(prototype, nullptr) << "Sec 8.24: 'extern function void test_method(int val);' is a function prototype";
  EXPECT_TRUE(prototype->getMethod()) << "Sec 8.6: the prototype is declared in the class body";
  EXPECT_EQ(prototype->getAccessType(), vpiExternAcc) << "Sec 8.24: the prototype is declared 'extern'";
  EXPECT_FALSE(prototype->getVirtual()) << "Sec 8.20: 'virtual' is not written";
  EXPECT_FALSE(prototype->getPure()) << "Sec 8.21: 'pure' is not written";
  EXPECT_EQ(prototype->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier is written";
}

TEST_F(ClassOutOfBlockMethodsTest, PrototypeSignatureIsVoidOfIntVal) {
  const hldb::FunctionDecl *const prototype = getPrototype();
  ASSERT_NE(prototype, nullptr);
  ASSERT_NE(prototype->getReturn(), nullptr);
  EXPECT_NE(prototype->getReturn()->getActual<hldb::VoidTypespec>(), nullptr) << "'function void' returns void";
  expectSingleIntInputVal(prototype->getIODecls(), "prototype test_method");
}

// --- out-of-block body ---------------------------------------------------------------

TEST_F(ClassOutOfBlockMethodsTest, ClassHasOneOutOfBlockBody) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getMethods(), nullptr) << "Sec 8.24: 'test_cls::test_method' is the body of a test_cls method";
  EXPECT_EQ(cls->getMethods()->size(), 1u);
  const hldb::Function *const body = getBody();
  ASSERT_NE(body, nullptr) << "Sec 8.24: the body of test_method is a function";
  EXPECT_EQ(body->getParent(), cls) << "Sec 8.24: the out-of-block body belongs to test_cls";
  EXPECT_TRUE(body->getMethod()) << "Sec 8.24: 'test_cls::test_method' is a method of test_cls";
  EXPECT_TRUE(body->getAutomatic()) << "Sec 8.6: methods of a class have automatic lifetime";
  EXPECT_FALSE(body->getVirtual()) << "Sec 8.20: test_method is not declared virtual";
  EXPECT_FALSE(body->getPure()) << "Sec 8.21: a method with a body is not pure";
}

// Sec 8.24: the out-of-block declaration matches the prototype exactly.
TEST_F(ClassOutOfBlockMethodsTest, BodySignatureIsVoidOfIntVal) {
  const hldb::Function *const body = getBody();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getReturn(), nullptr);
  EXPECT_NE(body->getReturn()->getActual<hldb::VoidTypespec>(), nullptr) << "'function void' returns void";
  expectSingleIntInputVal(body->getIODecls(), "body test_method");
}

// The crux of this file.
TEST_F(ClassOutOfBlockMethodsTest, PrototypeIsImplementedByOutOfBlockBody) {
  const hldb::FunctionDecl *const prototype = getPrototype();
  ASSERT_NE(prototype, nullptr);
  const hldb::Function *const body = getBody();
  ASSERT_NE(body, nullptr);
  EXPECT_EQ(prototype->getTaskFunc(), body) << "Sec 8.24: 'test_cls::test_method' is the body of the prototype";
}

TEST_F(ClassOutOfBlockMethodsTest, BodyDisplaysThenAddsValToA) {
  const hldb::Function *const body = getBody();
  ASSERT_NE(body, nullptr);
  const hldb::Begin *const block = body->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "the body of test_method holds two statements";
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 2u);

  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(block->getStmts()->at(0));
  ASSERT_NE(display, nullptr) << "stmt[0] is '$display(\"test_method\");'";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 1u);
  const hldb::Constant *const text = display->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(text, nullptr);
  EXPECT_EQ(text->getConstType(), vpiStringConst);
  EXPECT_EQ(text->getDecompile(), std::string_view("\"test_method\""));

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(block->getStmts()->at(1));
  ASSERT_NE(assign, nullptr) << "stmt[1] is 'a += val;'";
  EXPECT_TRUE(assign->getBlocking());
  EXPECT_EQ(assign->getOpType(), vpiAddOp) << "Sec 11.4.1: '+=' is an addition assignment";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("a"));
  ASSERT_NE(getPropertyA(), nullptr);
  EXPECT_EQ(lhs->getActual(), getPropertyA()) << "Sec 8.24: the out-of-block body sees the members of test_cls";
  const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getName(), std::string_view("val"));
  ASSERT_NE(rhs->getActual(), nullptr) << "'val' is the body's argument";
  EXPECT_EQ(rhs->getActual()->getParent(), body) << "'val' is the body's argument";
}

// --- initial block -------------------------------------------------------------------

TEST_F(ClassOutOfBlockMethodsTest, InitialBlockHasFiveStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 5u);
}

TEST_F(ClassOutOfBlockMethodsTest, FirstStmtConstructsTestObj) {
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(getInitialStmt(0));
  ASSERT_NE(assign, nullptr) << "stmt[0] is 'test_obj = new;'";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), getTestObj());
  const hldb::MethodFuncCall *const call = assign->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(call, nullptr) << "Sec 8.7: 'new' is a constructor call";
  EXPECT_EQ(call->getName(), std::string_view("new"));
  EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty()) << "'new' takes no argument here";
}

TEST_F(ClassOutOfBlockMethodsTest, SecondStmtAssignsTwelveToTestObjA) {
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(getInitialStmt(1));
  ASSERT_NE(assign, nullptr) << "stmt[1] is 'test_obj.a = 12;'";
  EXPECT_TRUE(assign->getBlocking());
  expectTestObjDotA(assign->getLhs<hldb::RefObj>());
  const hldb::Constant *const twelve = assign->getRhs<hldb::Constant>();
  ASSERT_NE(twelve, nullptr);
  EXPECT_EQ(twelve->getDecompile(), std::string_view("12"));
}

TEST_F(ClassOutOfBlockMethodsTest, ThirdStmtDisplaysTestObjA) { expectDisplayTestObjA(2); }

TEST_F(ClassOutOfBlockMethodsTest, FourthStmtCallsOutOfBlockMethodThroughHandle) {
  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(getInitialStmt(3));
  ASSERT_NE(call, nullptr) << "stmt[3] is 'test_obj.test_method(9);', a call of a method through an object";
  EXPECT_EQ(call->getName(), std::string_view("test_method"));
  const hldb::RefObj *const handle = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(handle, nullptr) << "the object 'test_obj' is the call's prefix";
  EXPECT_EQ(handle->getActual(), getTestObj());
  ASSERT_NE(getBody(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getBody()) << "Sec 8.24: 'test_method' is implemented by 'test_cls::test_method'";
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::Constant *const nine = call->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(nine, nullptr);
  EXPECT_EQ(nine->getDecompile(), std::string_view("9"));
}

TEST_F(ClassOutOfBlockMethodsTest, FifthStmtDisplaysTestObjA) { expectDisplayTestObjA(4); }

// --- diagnostics -------------------------------------------------------------------

TEST_F(ClassOutOfBlockMethodsTest, CompilesWithoutErrors) {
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
