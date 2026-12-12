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

// Tests for tests/Google/chapter-8/8.26.2--implements.sv (tags: 8.26.2)
//
//   15  module class_tb ();
//   16    interface class ihello;
//   17      pure virtual function void hello();
//   18    endclass
//   19
//   20    class Hello implements ihello;
//   21      virtual function void hello();
//   22        $display("hello world");
//   23      endfunction
//   24    endclass
//   25
//   26    Hello obj;
//   27
//   28    initial begin
//   29      obj = new;
//   30      obj.hello();
//   31    end
//   32  endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26: an interface class holds only pure virtual method prototypes
//     (and type/parameter declarations); it is declared 'interface class'.
//   - Sec 8.26.2: a non-interface class names the interface classes it
//     implements in an 'implements' list and shall provide an implementation
//     of every pure virtual method of them.
//   - Sec 8.21: a pure virtual method is a prototype without implementation.
//   - Sec 13.4.1: 'function void' returns no value.
//   - Sec 8.4, 8.7: 'Hello obj;' declares a class handle, 'new' constructs it.
//   - Sec 8.20: obj.hello() calls the virtual method of the object's class.
//
// Checked:
//   - The file compiles without errors.
//   - ihello is a user-defined interface class with no extends/implements and
//     exactly one method prototype, hello: a function, class method, virtual,
//     pure, returning void, with no arguments and no implementation; it has
//     no method with a body.
//   - Hello is a user-defined, non-interface class with no extends; its
//     implements list names exactly ihello and resolves to that class.
//   - Hello has a method with a body, hello: a virtual function returning
//     void, with no arguments, whose body is the $display call.
//   - The module variable obj is of class type Hello.
//   - The initial block holds two statements in order: 'obj = new' (a
//     blocking assignment to obj) and 'obj.hello()', a method call on the
//     prefix obj bound to Hello's hello.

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
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class ImplementsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.2--implements.hlc"}); }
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

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return process->getStmt<hldb::Begin>();
    }
    return nullptr;
  }
};

TEST_F(ImplementsTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Line 16: 'interface class ihello;' (Sec 8.26).
TEST_F(ImplementsTest, IhelloIsInterfaceClass) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr) << "interface class 'ihello' not found";
  EXPECT_EQ(ihello->getDefName(), std::string_view("ihello"));
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: declared 'interface class'";
  EXPECT_EQ(ihello->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(ihello->getExtends(), nullptr) << "no 'extends' is written";
  EXPECT_EQ(ihello->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
}

// Line 17: 'pure virtual function void hello();' (Sec 8.21, 8.26).
TEST_F(ImplementsTest, IhelloHasPureVirtualPrototypeHello) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE((ihello->getMethods() == nullptr) || ihello->getMethods()->empty())
      << "Sec 8.21: a pure virtual method has no implementation";
  ASSERT_NE(ihello->getTaskFuncDecls(), nullptr);
  EXPECT_EQ(ihello->getTaskFuncDecls()->size(), 1u) << "ihello declares exactly one method prototype";

  const hldb::FunctionDecl *const hello = hldb::findByName<hldb::FunctionDecl>("hello", ihello->getTaskFuncDecls());
  ASSERT_NE(hello, nullptr) << "function prototype 'hello' not found";
  EXPECT_TRUE(hello->getMethod()) << "hello is declared in class ihello";
  EXPECT_TRUE(hello->getVirtual()) << "Sec 8.26: declared 'virtual'";
  EXPECT_TRUE(hello->getPure()) << "Sec 8.21: declared 'pure'";
  EXPECT_EQ(hello->getTaskFunc(), nullptr) << "Sec 8.21: a pure virtual method has no implementation";
  EXPECT_TRUE((hello->getIODecls() == nullptr) || hello->getIODecls()->empty()) << "'hello()' has no arguments";
  ASSERT_NE(hello->getReturn(), nullptr) << "'function void' writes a return type";
  ASSERT_NE(hello->getReturn()->getActual(), nullptr);
  EXPECT_EQ(hello->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";
}

// Line 20: 'class Hello implements ihello;' (Sec 8.26.2).
TEST_F(ImplementsTest, HelloImplementsIhello) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr) << "class 'Hello' not found";
  EXPECT_FALSE(hello->getIsInterfaceClass()) << "Hello is declared 'class', not 'interface class'";
  EXPECT_EQ(hello->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(hello->getExtends(), nullptr) << "no 'extends' is written";

  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: an 'implements' list is written";
  const hldb::RefTypespecCollection *const types = implements->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u) << "'implements ihello' names exactly one interface class";
  const hldb::RefTypespec *const ihelloRef = types->at(0);
  EXPECT_EQ(ihelloRef->getName(), std::string_view("ihello"));
  const hldb::ClassTypespec *const ihelloType = ihelloRef->getActual<hldb::ClassTypespec>();
  ASSERT_NE(ihelloType, nullptr) << "'ihello' should resolve to a class type";
  EXPECT_EQ(ihelloType->getClassDefn(), getClass("ihello"));
}

// Lines 21-23: Hello provides the implementation of ihello's hello (Sec 8.26.2).
TEST_F(ImplementsTest, HelloImplementsMethodHello) {
  const hldb::ClassDefn *const cls = getClass("Hello");
  ASSERT_NE(cls, nullptr);
  const hldb::Function *const hello = hldb::findByName<hldb::Function>("hello", cls->getMethods());
  ASSERT_NE(hello, nullptr) << "method 'hello' with a body not found in Hello";
  EXPECT_TRUE(hello->getMethod());
  EXPECT_TRUE(hello->getVirtual()) << "declared 'virtual'";
  EXPECT_FALSE(hello->getPure()) << "Hello's hello has a body";
  EXPECT_TRUE((hello->getIODecls() == nullptr) || hello->getIODecls()->empty()) << "'hello()' has no arguments";
  ASSERT_NE(hello->getReturn(), nullptr);
  ASSERT_NE(hello->getReturn()->getActual(), nullptr);
  EXPECT_EQ(hello->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";

  const hldb::SysTaskCall *const display = hello->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "the body is the single statement '$display(\"hello world\");'";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
}

// Line 26: 'Hello obj;' declares a handle of class type Hello (Sec 8.4).
TEST_F(ImplementsTest, ObjIsHelloHandle) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const obj = hldb::findByName<hldb::Variable>("obj", top->getVariables());
  ASSERT_NE(obj, nullptr) << "variable 'obj' not found";
  ASSERT_NE(obj->getTypespec(), nullptr);
  const hldb::ClassTypespec *const type = obj->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(type, nullptr) << "obj is declared with class type Hello";
  EXPECT_EQ(type->getClassDefn(), getClass("Hello"));
}

// Lines 29-30: 'obj = new;' then 'obj.hello();' (Sec 8.7, 8.20).
TEST_F(ImplementsTest, InitialConstructsAndCallsHello) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr) << "initial begin ... end not found";
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const obj = hldb::findByName<hldb::Variable>("obj", top->getVariables());
  ASSERT_NE(obj, nullptr);

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "statement 1 is 'obj = new;'";
  EXPECT_TRUE(assign->getBlocking());
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("obj"));
  EXPECT_EQ(lhs->getActual(), obj);
  EXPECT_NE(assign->getRhs(), nullptr) << "'new' constructs the object";

  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(call, nullptr) << "statement 2 is the method call 'obj.hello();'";
  EXPECT_EQ(call->getName(), std::string_view("hello"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("obj"));
  EXPECT_EQ(prefix->getActual(), obj);
  const hldb::ClassDefn *const cls = getClass("Hello");
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("hello", cls->getMethods()))
      << "obj is a Hello handle, so obj.hello() calls Hello's hello";
  EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
