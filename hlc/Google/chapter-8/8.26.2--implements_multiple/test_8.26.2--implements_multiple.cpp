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

// Tests for tests/Google/chapter-8/8.26.2--implements_multiple.sv (tags: 8.26.2)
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
//   24    class Hello implements ihello, itest;
//   25      virtual function void hello();
//   26        $display("hello world");
//   27      endfunction
//   28      virtual function void test();
//   29        $display("test");
//   30      endfunction
//   31    endclass
//   32
//   33    Hello obj;
//   34
//   35    initial begin
//   36      obj = new;
//   37      obj.hello();
//   38      obj.test();
//   39    end
//   40  endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26: an interface class holds only pure virtual method prototypes.
//   - Sec 8.26.2: a class may implement more than one interface class; the
//     'implements' list names them, and the class shall provide an
//     implementation of every pure virtual method of each.
//   - Sec 8.21: a pure virtual method is a prototype without implementation.
//   - Sec 13.4.1: 'function void' returns no value.
//   - Sec 8.20: obj.hello() / obj.test() call the virtual methods of Hello.
//
// Checked:
//   - The file compiles without errors.
//   - ihello and itest are user-defined interface classes with no
//     extends/implements; each has exactly one pure virtual void function
//     prototype without arguments or implementation (hello, test).
//   - Hello is a non-interface class with no extends; its implements list
//     names ihello then itest, in source order, each resolving to the
//     interface class of that name.
//   - Hello has the methods hello and test with a body, both virtual void
//     functions without arguments.
//   - obj is a Hello handle; the initial block is 'obj = new', 'obj.hello()',
//     'obj.test()' in order, each call on prefix obj bound to Hello's method.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/implements.h>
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

class ImplementsMultipleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.2--implements_multiple.hlc"}); }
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

  static const hldb::Function *getHelloMethod(std::string_view name) {
    const hldb::ClassDefn *const cls = getClass("Hello");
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
    const hldb::Function *const method = getHelloMethod(name);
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

  // Statement 'index' of the initial block is 'obj.<name>();', bound to Hello's method.
  static void checkMethodCall(size_t index, std::string_view name) {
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
    const hldb::Function *const method = getHelloMethod(name);
    ASSERT_NE(method, nullptr);
    EXPECT_EQ(call->getTaskFunc(), method) << "obj is a Hello handle, so the call binds to Hello's " << name;
    EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty());
  }
};

TEST_F(ImplementsMultipleTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Lines 16-18.
TEST_F(ImplementsMultipleTest, IhelloIsInterfaceClassWithPrototypeHello) { checkInterfaceClass("ihello", "hello"); }

// Lines 20-22.
TEST_F(ImplementsMultipleTest, ItestIsInterfaceClassWithPrototypeTest) { checkInterfaceClass("itest", "test"); }

// Line 24: 'class Hello implements ihello, itest;' (Sec 8.26.2).
TEST_F(ImplementsMultipleTest, HelloImplementsIhelloAndItestInOrder) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr) << "class 'Hello' not found";
  EXPECT_FALSE(hello->getIsInterfaceClass());
  EXPECT_EQ(hello->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(hello->getExtends(), nullptr) << "no 'extends' is written";

  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: an 'implements' list is written";
  const hldb::RefTypespecCollection *const types = implements->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 2u) << "'implements ihello, itest' names two interface classes";
  const std::string_view expected[2] = {"ihello", "itest"};
  for (size_t index = 0; index < 2; ++index) {
    const hldb::RefTypespec *const ref = types->at(index);
    EXPECT_EQ(ref->getName(), expected[index]) << "implemented class " << (index + 1) << " in source order";
    const hldb::ClassTypespec *const type = ref->getActual<hldb::ClassTypespec>();
    ASSERT_NE(type, nullptr) << expected[index] << " should resolve to a class type";
    EXPECT_EQ(type->getClassDefn(), getClass(expected[index]));
  }
}

// Lines 25-30: Hello implements both prototypes (Sec 8.26.2).
TEST_F(ImplementsMultipleTest, HelloImplementsMethodHello) { checkHelloMethod("hello"); }

TEST_F(ImplementsMultipleTest, HelloImplementsMethodTest) { checkHelloMethod("test"); }

TEST_F(ImplementsMultipleTest, HelloHasExactlyTwoMethods) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  ASSERT_NE(hello->getMethods(), nullptr);
  EXPECT_EQ(hello->getMethods()->size(), 2u);
}

// Line 33: 'Hello obj;' (Sec 8.4).
TEST_F(ImplementsMultipleTest, ObjIsHelloHandle) {
  const hldb::Variable *const obj = getObj();
  ASSERT_NE(obj, nullptr) << "variable 'obj' not found";
  ASSERT_NE(obj->getTypespec(), nullptr);
  const hldb::ClassTypespec *const type = obj->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getClassDefn(), getClass("Hello"));
}

// Lines 35-39.
TEST_F(ImplementsMultipleTest, InitialHasThreeStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr) << "initial begin ... end not found";
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 3u);
}

// Line 36: 'obj = new;' (Sec 8.7).
TEST_F(ImplementsMultipleTest, FirstStatementConstructsObj) {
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

// Lines 37-38 (Sec 8.20).
TEST_F(ImplementsMultipleTest, SecondStatementCallsHello) { checkMethodCall(1, "hello"); }

TEST_F(ImplementsMultipleTest, ThirdStatementCallsTest) { checkMethodCall(2, "test"); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
