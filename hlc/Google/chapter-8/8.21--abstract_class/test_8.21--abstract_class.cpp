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

// Tests for 8.21--abstract_class.sv (tags: 8.21)
//   module class_tb ();
//     virtual class base_cls;
//       pure virtual function void print();
//     endclass
//
//     class test_cls extends base_cls;
//       int a = 2;
//       virtual function void print();
//         $display(a);
//       endfunction
//     endclass
//
//     test_cls test_obj;
//
//     initial begin
//       test_obj = new;
//
//       test_obj.print();
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.21 (Abstract classes and pure virtual methods): 'virtual class' declares an
// abstract class, which may declare pure virtual methods -- prototypes with no implementation. A
// non-abstract class extending it shall provide an implementation for every pure virtual method;
// such a class may be constructed. Sec 8.20: the override has the same name and prototype as the
// base method.
//
// Checked:
//   - base_cls is a virtual (abstract) class; test_cls, which extends it, is not
//   - base_cls declares 'print' as a prototype only: a function prototype flagged virtual and pure,
//     returning void, with no implementation, and no method body named 'print' in base_cls
//   - test_cls implements 'print': a virtual, non-pure function returning void whose body
//     '$display(a)' reads test_cls's property 'a' (initialized to 2)
//   - test_obj is a test_cls handle; 'test_obj = new;' constructs it; 'test_obj.print();' is a
//     method call naming test_cls::print
//   - the file compiles without errors (constructing the non-abstract test_cls is legal)

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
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
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

namespace hlc {

class AbstractClassTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.21--abstract_class.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view defName) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(defName, top->getClassDefns());
  }

  static const hldb::FunctionDecl *getBasePrototype() {
    const hldb::ClassDefn *const base = getClass("base_cls");
    return (base == nullptr) ? nullptr : hldb::findByName<hldb::FunctionDecl>("print", base->getTaskFuncDecls());
  }

  static const hldb::Function *getTestPrint() {
    const hldb::ClassDefn *const test = getClass("test_cls");
    return (test == nullptr) ? nullptr : hldb::findByName<hldb::Function>("print", test->getMethods());
  }

  static const hldb::Variable *getTestObj() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("test_obj", top->getVariables());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || (top->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    return (init == nullptr) ? nullptr : init->getStmt<hldb::Begin>();
  }
};

// --- classes ------------------------------------------------------------------------------

TEST_F(AbstractClassTest, BaseClsIsAbstract) {
  const hldb::ClassDefn *const base = getClass("base_cls");
  ASSERT_NE(base, nullptr);
  EXPECT_TRUE(base->getVirtual()) << "base_cls is declared 'virtual class' (Sec 8.21)";
  EXPECT_EQ(hldb::getBaseClass(base), nullptr) << "base_cls has no 'extends' clause";
}

TEST_F(AbstractClassTest, TestClsIsConcreteAndExtendsBaseCls) {
  const hldb::ClassDefn *const base = getClass("base_cls");
  const hldb::ClassDefn *const test = getClass("test_cls");
  ASSERT_NE(base, nullptr);
  ASSERT_NE(test, nullptr);
  EXPECT_FALSE(test->getVirtual()) << "test_cls is declared 'class', not 'virtual class'";
  EXPECT_EQ(hldb::getBaseClass(test), base);
  EXPECT_EQ(hldb::findByDefName<hldb::ClassDefn>("test_cls", base->getDerivedClasses()), test);
}

TEST_F(AbstractClassTest, BasePrintIsPureVirtualPrototype) {
  const hldb::FunctionDecl *const proto = getBasePrototype();
  ASSERT_NE(proto, nullptr) << "'pure virtual function void print();' should be a function prototype of base_cls";
  EXPECT_TRUE(proto->getMethod());
  EXPECT_TRUE(proto->getVirtual());
  EXPECT_TRUE(proto->getPure()) << "'pure virtual' marks a method with no implementation (Sec 8.21)";
  EXPECT_TRUE((proto->getIODecls() == nullptr) || proto->getIODecls()->empty()) << "print() has no arguments";
  ASSERT_NE(proto->getReturn(), nullptr);
  ASSERT_NE(proto->getReturn()->getActual(), nullptr);
  EXPECT_EQ(proto->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);
}

TEST_F(AbstractClassTest, BasePrintHasNoImplementation) {
  const hldb::ClassDefn *const base = getClass("base_cls");
  ASSERT_NE(base, nullptr);
  const hldb::FunctionDecl *const proto = getBasePrototype();
  ASSERT_NE(proto, nullptr);
  EXPECT_EQ(proto->getTaskFunc(), nullptr) << "a pure virtual method has no body (Sec 8.21)";
  EXPECT_EQ(hldb::findByName<hldb::Function>("print", base->getMethods()), nullptr)
      << "base_cls provides no implementation of print()";
}

TEST_F(AbstractClassTest, TestClsImplementsPrint) {
  const hldb::Function *const print = getTestPrint();
  ASSERT_NE(print, nullptr) << "test_cls should implement print() with a body";
  EXPECT_TRUE(print->getMethod());
  EXPECT_TRUE(print->getVirtual());
  EXPECT_FALSE(print->getPure());
  EXPECT_TRUE((print->getIODecls() == nullptr) || print->getIODecls()->empty())
      << "the override keeps the prototype of base_cls::print: no arguments (Sec 8.20)";
  ASSERT_NE(print->getReturn(), nullptr);
  ASSERT_NE(print->getReturn()->getActual(), nullptr);
  EXPECT_EQ(print->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);
}

TEST_F(AbstractClassTest, TestClsPrintDisplaysOwnProperty) {
  const hldb::ClassDefn *const test = getClass("test_cls");
  ASSERT_NE(test, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", test->getVariables());
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(a->getExpr<hldb::Constant>()->getDecompile(), std::string_view("2"));

  const hldb::Function *const print = getTestPrint();
  ASSERT_NE(print, nullptr);
  const hldb::SysTaskCall *const display = print->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr);
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 1u);
  const hldb::RefObj *const ref = display->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("a"));
  EXPECT_EQ(ref->getActual(), a);
}

// --- module variable and initial block ----------------------------------------------------

TEST_F(AbstractClassTest, TestObjIsTestClsHandle) {
  const hldb::Variable *const testObj = getTestObj();
  ASSERT_NE(testObj, nullptr);
  const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(testObj);
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getClassDefn(), getClass("test_cls"));
}

TEST_F(AbstractClassTest, InitialConstructsAndCallsPrint) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "statement 0 should be 'test_obj = new;'";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), getTestObj());
  EXPECT_NE(assign->getRhs(), nullptr);

  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(call, nullptr) << "statement 1 should be the method call 'test_obj.print()'";
  EXPECT_EQ(call->getName(), std::string_view("print"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getActual(), getTestObj());
  ASSERT_NE(getTestPrint(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getTestPrint()) << "test_obj is a test_cls handle, so the call names test_cls::print";
}

// --- compiler diagnostics ---------------------------------------------------------------------

TEST_F(AbstractClassTest, CompilerReportsNoErrors) {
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
