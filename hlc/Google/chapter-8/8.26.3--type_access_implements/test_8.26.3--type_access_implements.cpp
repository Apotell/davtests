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

// Tests for tests/Google/chapter-8/8.26.3--type_access_implements.sv (tags: 8.26.3)
//
//   16  module class_tb ();
//   17    interface class ihello;
//   18      typedef int int_t;
//   19      pure virtual function void hello(int_t val);
//   20    endclass
//   21
//   22    class Hello implements ihello;
//   23      virtual function void hello(ihello::int_t val);
//   24        $display(":assert:(%d == 12)", val);
//   25      endfunction
//   26    endclass
//   27
//   28    Hello obj;
//   29
//   30    initial begin
//   31      obj = new;
//   32      obj.hello(12);
//   33    end
//   34  endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26.3: type declarations of an interface class are not inherited
//     by a class that implements it; they are reached with the class scope
//     resolution operator, as 'ihello::int_t' on line 23 does.
//   - Sec 8.23: 'ihello::int_t' names the typedef int_t of class ihello.
//   - Sec 8.26.2: Hello implements ihello and provides hello.
//   - Sec 13.4: a function argument with no direction is an input.
//   - Sec 8.20: obj.hello(12) calls Hello's hello with the argument 12.
//
// Checked:
//   - The file compiles without errors.
//   - ihello is an interface class declaring the typedef int_t (aliasing
//     int) and the pure virtual void prototype hello(int_t val), whose val is
//     an input of ihello's int_t.
//   - Hello is a non-interface class with no extends; its implements list
//     names exactly ihello; Hello declares no typedef of its own.
//   - Hello's hello is a virtual void function with one input argument val
//     whose type 'ihello::int_t' resolves to ihello's typedef int_t.
//   - The body is '$display(..., val)'; the 'val' argument refers to the
//     argument val of Hello's hello.
//   - obj is a Hello handle; the initial block is 'obj = new' followed by
//     'obj.hello(12)', a method call on obj bound to Hello's hello with one
//     argument, the constant 12.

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
#include <hldb/implements.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_task_call.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class TypeAccessImplementsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.3--type_access_implements.hlc"}); }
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

  // The typedef int_t declared in ihello (line 18).
  static const hldb::Typedef *getIntT() {
    const hldb::ClassDefn *const ihello = getClass("ihello");
    if (ihello == nullptr) return nullptr;
    return hldb::findByName<hldb::Typedef>("int_t", ihello->getTypedefs());
  }

  // Hello's implementation of hello (lines 23-25).
  static const hldb::Function *getHelloMethod() {
    const hldb::ClassDefn *const cls = getClass("Hello");
    if (cls == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>("hello", cls->getMethods());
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
};

TEST_F(TypeAccessImplementsTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Lines 17-18: interface class ihello declares 'typedef int int_t;' (Sec 8.26).
TEST_F(TypeAccessImplementsTest, IhelloIsInterfaceClassWithTypedefIntT) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr) << "interface class 'ihello' not found";
  EXPECT_TRUE(ihello->getIsInterfaceClass());
  EXPECT_EQ(ihello->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(ihello->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
  EXPECT_EQ(ihello->getExtends(), nullptr) << "no 'extends' is written";

  const hldb::Typedef *const intT = getIntT();
  ASSERT_NE(intT, nullptr) << "typedef 'int_t' not found in ihello";
  ASSERT_NE(intT->getAlias(), nullptr);
  const hldb::IntTypespec *const intType = intT->getAlias()->getActual<hldb::IntTypespec>();
  ASSERT_NE(intType, nullptr) << "int_t aliases int";
  EXPECT_TRUE(intType->getSigned()) << "Sec 6.11: int is signed";
}

// Line 19: 'pure virtual function void hello(int_t val);'.
TEST_F(TypeAccessImplementsTest, IhelloHasPureVirtualPrototypeHello) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE((ihello->getMethods() == nullptr) || ihello->getMethods()->empty())
      << "Sec 8.21: a pure virtual method has no implementation";
  const hldb::FunctionDecl *const hello = hldb::findByName<hldb::FunctionDecl>("hello", ihello->getTaskFuncDecls());
  ASSERT_NE(hello, nullptr) << "function prototype 'hello' not found";
  EXPECT_TRUE(hello->getVirtual()) << "Sec 8.26: declared 'virtual'";
  EXPECT_TRUE(hello->getPure()) << "Sec 8.21: declared 'pure'";
  EXPECT_EQ(hello->getTaskFunc(), nullptr) << "Sec 8.21: no implementation";
  ASSERT_NE(hello->getReturn(), nullptr);
  ASSERT_NE(hello->getReturn()->getActual(), nullptr);
  EXPECT_EQ(hello->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";

  ASSERT_NE(hello->getIODecls(), nullptr);
  ASSERT_EQ(hello->getIODecls()->size(), 1u);
  const hldb::IODecl *const val = hello->getIODecls()->at(0);
  EXPECT_EQ(val->getName(), std::string_view("val"));
  EXPECT_EQ(val->getDirection(), vpiInput) << "Sec 13.4: no direction is written, so it is an input";
  ASSERT_NE(val->getTypespec(), nullptr);
  const hldb::TypedefTypespec *const type = val->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(type, nullptr) << "int_t should resolve to a typedef";
  EXPECT_EQ(type->getTypedef(), getIntT()) << "int_t is ihello's own typedef";
}

// Line 22: 'class Hello implements ihello;' (Sec 8.26.2).
TEST_F(TypeAccessImplementsTest, HelloImplementsIhello) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr) << "class 'Hello' not found";
  EXPECT_FALSE(hello->getIsInterfaceClass());
  EXPECT_EQ(hello->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(hello->getExtends(), nullptr) << "no 'extends' is written";
  EXPECT_TRUE((hello->getTypedefs() == nullptr) || hello->getTypedefs()->empty())
      << "Hello declares no type, and implementing does not inherit ihello's (Sec 8.26.3)";

  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr);
  const hldb::RefTypespecCollection *const types = implements->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u);
  EXPECT_EQ(types->at(0)->getName(), std::string_view("ihello"));
  const hldb::ClassTypespec *const ihelloType = types->at(0)->getActual<hldb::ClassTypespec>();
  ASSERT_NE(ihelloType, nullptr);
  EXPECT_EQ(ihelloType->getClassDefn(), getClass("ihello"));
}

// Line 23: 'virtual function void hello(ihello::int_t val);' -- the scope
// resolved 'ihello::int_t' names ihello's typedef (Sec 8.23, 8.26.3).
TEST_F(TypeAccessImplementsTest, HelloMethodArgumentIsScopeResolvedIntT) {
  const hldb::Function *const hello = getHelloMethod();
  ASSERT_NE(hello, nullptr) << "method 'hello' with a body not found in Hello";
  EXPECT_TRUE(hello->getMethod());
  EXPECT_TRUE(hello->getVirtual()) << "declared 'virtual'";
  EXPECT_FALSE(hello->getPure()) << "it has a body";
  ASSERT_NE(hello->getReturn(), nullptr);
  ASSERT_NE(hello->getReturn()->getActual(), nullptr);
  EXPECT_EQ(hello->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";

  ASSERT_NE(hello->getIODecls(), nullptr);
  ASSERT_EQ(hello->getIODecls()->size(), 1u);
  const hldb::IODecl *const val = hello->getIODecls()->at(0);
  EXPECT_EQ(val->getName(), std::string_view("val"));
  EXPECT_EQ(val->getDirection(), vpiInput) << "Sec 13.4: no direction is written, so it is an input";
  ASSERT_NE(val->getTypespec(), nullptr) << "'ihello::int_t val' has an explicit type";
  const hldb::TypedefTypespec *const type = val->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(type, nullptr) << "'ihello::int_t' should resolve to a typedef";
  ASSERT_NE(getIntT(), nullptr);
  EXPECT_EQ(type->getTypedef(), getIntT()) << "'ihello::int_t' is the typedef int_t of class ihello";
  EXPECT_NE(hldb::getTypedefTarget<hldb::IntTypespec>(val), nullptr) << "ihello::int_t is int";
}

// Line 24: '$display(":assert:(%d == 12)", val);' -- val is the argument.
TEST_F(TypeAccessImplementsTest, HelloMethodDisplaysArgumentVal) {
  const hldb::Function *const hello = getHelloMethod();
  ASSERT_NE(hello, nullptr);
  const hldb::SysTaskCall *const display = hello->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "the body is the single statement '$display(...);'";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);

  const hldb::Constant *const format = display->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(format, nullptr);
  EXPECT_EQ(format->getDecompile(), std::string_view("\":assert:(%d == 12)\""));

  const hldb::RefObj *const val = display->getArguments()->at(1)->getHighConn<hldb::RefObj>();
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getName(), std::string_view("val"));
  ASSERT_NE(val->getActual(), nullptr) << "val is the argument of hello";
  EXPECT_EQ(val->getActual()->getName(), std::string_view("val"));
  EXPECT_EQ(hldb::getParent<hldb::Function>(val->getActual()), hello) << "val is declared by Hello's hello";
}

// Line 28: 'Hello obj;' (Sec 8.4).
TEST_F(TypeAccessImplementsTest, ObjIsHelloHandle) {
  const hldb::Variable *const obj = getObj();
  ASSERT_NE(obj, nullptr) << "variable 'obj' not found";
  ASSERT_NE(obj->getTypespec(), nullptr);
  const hldb::ClassTypespec *const type = obj->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getClassDefn(), getClass("Hello"));
}

// Lines 31-32: 'obj = new;' then 'obj.hello(12);' (Sec 8.7, 8.20).
TEST_F(TypeAccessImplementsTest, InitialConstructsAndCallsHelloWith12) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr) << "initial begin ... end not found";
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "statement 1 is 'obj = new;'";
  EXPECT_TRUE(assign->getBlocking());
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("obj"));
  EXPECT_EQ(lhs->getActual(), getObj());
  EXPECT_NE(assign->getRhs(), nullptr);

  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(call, nullptr) << "statement 2 is the method call 'obj.hello(12);'";
  EXPECT_EQ(call->getName(), std::string_view("hello"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("obj"));
  EXPECT_EQ(prefix->getActual(), getObj());
  ASSERT_NE(getHelloMethod(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getHelloMethod()) << "obj is a Hello handle, so the call binds to Hello's hello";

  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::Constant *const twelve = call->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(twelve, nullptr) << "the argument is the literal 12";
  EXPECT_EQ(twelve->getDecompile(), std::string_view("12"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
