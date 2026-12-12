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

// Tests for tests/Google/chapter-8/8.26.2--implements_extends.sv (tags: 8.26.2)
//
//   15  module class_tb ();
//   16    interface class ihello;
//   17      pure virtual function void hello();
//   18    endclass
//   19
//   20    interface class itest;
//   21      pure virtual function void test();
//   22    endclass
//   23
//   24    class base;
//   25      function method();
//   26        $display("method");
//   27      endfunction
//   28    endclass
//   29
//   30    class Hello extends base implements ihello, itest;
//   31      virtual function void hello();
//   32        $display("hello world");
//   33      endfunction
//   34      virtual function void test();
//   35        $display("test");
//   36      endfunction
//   37    endclass
//   38
//   39    Hello obj;
//   40
//   41    initial begin
//   42      obj = new;
//   43      obj.method();
//   44      obj.hello();
//   45      obj.test();
//   46    end
//   47  endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26: an interface class holds only pure virtual method prototypes.
//   - Sec 8.26.2 / A.1.2: a class may both extend one class and implement
//     interface classes: 'class C extends B implements I1, I2;'. The extends
//     relation and the implements list are separate: base is the superclass
//     of Hello, ihello and itest are implemented, not inherited from.
//   - Sec 8.13: Hello inherits base's method; obj.method() calls it.
//   - Sec 13.4, 13.4.1: 'function method();' has an implicit return type, so it
//     returns a value (logic); "Calling a nonvoid function as if it has no
//     return value shall be legal, but shall issue a warning" -- line 43.
//   - Sec 8.21: a pure virtual method is a prototype without implementation.
//
// Checked:
//   - The file compiles without errors; the call 'obj.method();' on line 43,
//     which discards a return value, is reported with a warning.
//   - ihello and itest are interface classes, each with exactly one pure
//     virtual void function prototype (hello, test) without implementation.
//   - base is a non-interface class without extends/implements; its method
//     'method' has a body, is not virtual and returns logic.
//   - Hello extends exactly base (Hello is a derived class of base) and
//     implements ihello then itest, in source order.
//   - Hello has the methods hello and test with a body (virtual void
//     functions); it does not redeclare method.
//   - obj is a Hello handle; the initial block is 'obj = new' followed by
//     the calls method, hello, test on prefix obj, bound respectively to
//     base's method (inherited) and Hello's hello and test.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/implements.h>
#include <hldb/logic_typespec.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class ImplementsExtendsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.2--implements_extends.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    if (m_design == nullptr) return nullptr;
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }

  static const hldb::Function *getMethod(std::string_view className, std::string_view name) {
    const hldb::ClassDefn *const cls = getClass(className);
    if (cls == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>(name, cls->getMethods());
  }

  static const hldb::Variable *getObj() {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByName<hldb::Variable>("obj", top->getVariables());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return process->getStmt<hldb::Begin>();
    }
    return nullptr;
  }

  // Interface class 'className' declares exactly one prototype, 'methodName':
  // pure virtual void function, no arguments, no implementation (Sec 8.21, 8.26).
  static void checkInterfaceClass(std::string_view className, std::string_view methodName) {
    const hldb::ClassDefn *const cls = getClass(className);
    ASSERT_NE(cls, nullptr) << "interface class '" << className << "' not found";
    EXPECT_TRUE(cls->getIsInterfaceClass()) << "Sec 8.26: " << className << " is declared 'interface class'";
    EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
    EXPECT_EQ(cls->getExtends(), nullptr) << "no 'extends' is written";
    EXPECT_EQ(cls->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
    EXPECT_TRUE((cls->getMethods() == nullptr) || cls->getMethods()->empty())
        << "Sec 8.21: a pure virtual method has no implementation";
    ASSERT_NE(cls->getTaskFuncDecls(), nullptr);
    EXPECT_EQ(cls->getTaskFuncDecls()->size(), 1u);

    const hldb::FunctionDecl *const method = hldb::findByName<hldb::FunctionDecl>(methodName, cls->getTaskFuncDecls());
    ASSERT_NE(method, nullptr) << "function prototype '" << methodName << "' not found";
    EXPECT_TRUE(method->getMethod());
    EXPECT_TRUE(method->getVirtual()) << "Sec 8.26: declared 'virtual'";
    EXPECT_TRUE(method->getPure()) << "Sec 8.21: declared 'pure'";
    EXPECT_EQ(method->getTaskFunc(), nullptr) << "Sec 8.21: no implementation";
    EXPECT_TRUE((method->getIODecls() == nullptr) || method->getIODecls()->empty()) << "no arguments are written";
    ASSERT_NE(method->getReturn(), nullptr);
    ASSERT_NE(method->getReturn()->getActual(), nullptr);
    EXPECT_EQ(method->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";
  }

  // Hello's method 'name' has a body: virtual void function, no arguments.
  static void checkHelloMethod(std::string_view name) {
    const hldb::Function *const method = getMethod("Hello", name);
    ASSERT_NE(method, nullptr) << "method '" << name << "' with a body not found in Hello";
    EXPECT_TRUE(method->getMethod());
    EXPECT_TRUE(method->getVirtual()) << "declared 'virtual'";
    EXPECT_FALSE(method->getPure()) << "it has a body";
    EXPECT_TRUE((method->getIODecls() == nullptr) || method->getIODecls()->empty()) << "no arguments are written";
    ASSERT_NE(method->getReturn(), nullptr);
    ASSERT_NE(method->getReturn()->getActual(), nullptr);
    EXPECT_EQ(method->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";
    EXPECT_NE(method->getStmt(), nullptr) << "the body is a $display call";
  }

  // Statement 'index' of the initial block is 'obj.<name>();', bound to 'expected'.
  static void checkMethodCall(size_t index, std::string_view name, const hldb::Function *expected) {
    const hldb::Begin *const begin = getInitialBegin();
    ASSERT_NE(begin, nullptr);
    ASSERT_NE(begin->getStmts(), nullptr);
    ASSERT_GT(begin->getStmts()->size(), index);
    const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(index));
    ASSERT_NE(call, nullptr) << "statement " << (index + 1) << " is the method call 'obj." << name << "();'";
    EXPECT_EQ(call->getName(), name);
    const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
    ASSERT_NE(prefix, nullptr);
    EXPECT_EQ(prefix->getName(), std::string_view("obj"));
    EXPECT_EQ(prefix->getActual(), getObj());
    ASSERT_NE(expected, nullptr);
    EXPECT_EQ(call->getTaskFunc(), expected);
    EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty());
  }
};

TEST_F(ImplementsExtendsTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Line 43: 'obj.method();' discards the value returned by base's method
// (Sec 13.4.1: legal, "but shall issue a warning").
TEST_F(ImplementsExtendsTest, ReportsUnusedReturnValueOfMethod) {
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, "method", 43), nullptr)
      << "Sec 13.4.1: calling the nonvoid function 'method' as a statement shall issue a warning";
}

// Lines 16-18.
TEST_F(ImplementsExtendsTest, IhelloIsInterfaceClassWithPrototypeHello) { checkInterfaceClass("ihello", "hello"); }

// Lines 20-22.
TEST_F(ImplementsExtendsTest, ItestIsInterfaceClassWithPrototypeTest) { checkInterfaceClass("itest", "test"); }

// Lines 24-28: 'class base;' with a non-virtual method of implicit return type.
TEST_F(ImplementsExtendsTest, BaseIsPlainClassWithMethod) {
  const hldb::ClassDefn *const base = getClass("base");
  ASSERT_NE(base, nullptr) << "class 'base' not found";
  EXPECT_FALSE(base->getIsInterfaceClass());
  EXPECT_EQ(base->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(base->getExtends(), nullptr) << "no 'extends' is written";
  EXPECT_EQ(base->getImplements(), nullptr) << "no 'implements' is written";

  const hldb::Function *const method = getMethod("base", "method");
  ASSERT_NE(method, nullptr) << "method 'method' not found in base";
  EXPECT_TRUE(method->getMethod());
  EXPECT_FALSE(method->getVirtual()) << "'virtual' is not written and base has no superclass";
  EXPECT_TRUE((method->getIODecls() == nullptr) || method->getIODecls()->empty()) << "'method()' has no arguments";
  ASSERT_NE(method->getReturn(), nullptr) << "Sec 13.4: the implicit return type is logic";
  ASSERT_NE(method->getReturn()->getActual(), nullptr);
  EXPECT_EQ(method->getReturn()->getActual()->getAnyType(), hldb::AnyType::LogicTypespec)
      << "Sec 13.4: the implicit return type is logic";
}

// Line 30: 'class Hello extends base ...' (Sec 8.13).
TEST_F(ImplementsExtendsTest, HelloExtendsBase) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr) << "class 'Hello' not found";
  EXPECT_FALSE(hello->getIsInterfaceClass());
  EXPECT_EQ(hello->getClassType(), vpiUserDefinedClass);

  const hldb::Extends *const extends = hello->getExtends();
  ASSERT_NE(extends, nullptr) << "Sec 8.13: an 'extends' clause is written";
  const hldb::RefTypespecCollection *const types = extends->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u) << "a class extends exactly one class";
  EXPECT_EQ(types->at(0)->getName(), std::string_view("base"));
  const hldb::ClassTypespec *const baseType = types->at(0)->getActual<hldb::ClassTypespec>();
  ASSERT_NE(baseType, nullptr);
  EXPECT_EQ(baseType->getClassDefn(), getClass("base"));
  EXPECT_EQ(hldb::getBaseClass(hello), getClass("base"));
}

TEST_F(ImplementsExtendsTest, HelloIsDerivedClassOfBase) {
  const hldb::ClassDefn *const base = getClass("base");
  ASSERT_NE(base, nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::ClassDefn>("Hello", base->getDerivedClasses()), nullptr)
      << "Hello extends base, so it is a derived class of base";
}

// Line 30: '... implements ihello, itest;' (Sec 8.26.2).
TEST_F(ImplementsExtendsTest, HelloImplementsIhelloAndItestInOrder) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: an 'implements' list is written";
  const hldb::RefTypespecCollection *const types = implements->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 2u) << "'implements ihello, itest' names two interface classes; base is not one";
  const std::string_view expected[2] = {"ihello", "itest"};
  for (size_t index = 0; index < 2; ++index) {
    const hldb::RefTypespec *const ref = types->at(index);
    EXPECT_EQ(ref->getName(), expected[index]) << "implemented class " << (index + 1) << " in source order";
    const hldb::ClassTypespec *const type = ref->getActual<hldb::ClassTypespec>();
    ASSERT_NE(type, nullptr) << expected[index] << " should resolve to a class type";
    EXPECT_EQ(type->getClassDefn(), getClass(expected[index]));
  }
}

// Lines 31-36: Hello implements both prototypes (Sec 8.26.2).
TEST_F(ImplementsExtendsTest, HelloImplementsMethodHello) { checkHelloMethod("hello"); }

TEST_F(ImplementsExtendsTest, HelloImplementsMethodTest) { checkHelloMethod("test"); }

// Hello declares only hello and test; method is inherited from base, not redeclared.
TEST_F(ImplementsExtendsTest, HelloHasExactlyTwoMethods) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  ASSERT_NE(hello->getMethods(), nullptr);
  EXPECT_EQ(hello->getMethods()->size(), 2u);
  EXPECT_EQ(hldb::findByName<hldb::Function>("method", hello->getMethods()), nullptr)
      << "Hello does not redeclare method";
}

// Line 39: 'Hello obj;' (Sec 8.4).
TEST_F(ImplementsExtendsTest, ObjIsHelloHandle) {
  const hldb::Variable *const obj = getObj();
  ASSERT_NE(obj, nullptr) << "variable 'obj' not found";
  ASSERT_NE(obj->getTypespec(), nullptr);
  const hldb::ClassTypespec *const type = obj->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getClassDefn(), getClass("Hello"));
}

// Lines 41-46.
TEST_F(ImplementsExtendsTest, InitialHasFourStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr) << "initial begin ... end not found";
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 4u);
}

// Line 42: 'obj = new;' (Sec 8.7).
TEST_F(ImplementsExtendsTest, FirstStatementConstructsObj) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_GT(begin->getStmts()->size(), 0u);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "statement 1 is 'obj = new;'";
  EXPECT_TRUE(assign->getBlocking());
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("obj"));
  EXPECT_EQ(lhs->getActual(), getObj());
  EXPECT_NE(assign->getRhs(), nullptr);
}

// Line 43: method is inherited from base (Sec 8.13).
TEST_F(ImplementsExtendsTest, SecondStatementCallsInheritedMethod) {
  checkMethodCall(1, "method", getMethod("base", "method"));
}

// Lines 44-45 (Sec 8.20).
TEST_F(ImplementsExtendsTest, ThirdStatementCallsHello) { checkMethodCall(2, "hello", getMethod("Hello", "hello")); }

TEST_F(ImplementsExtendsTest, FourthStatementCallsTest) { checkMethodCall(3, "test", getMethod("Hello", "test")); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
