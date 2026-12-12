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

// Tests for tests/Google/chapter-8/8.26.3--type_access_implements_invalid.sv
// (tags: 8.26.3; should fail: typedefs are not inherited by 'implements')
//
//   17  module class_tb ();
//   18    interface class ihello;
//   19      typedef int int_t;
//   20      pure virtual function void hello(int_t val);
//   21    endclass
//   22
//   23    class Hello implements ihello;
//   24      virtual function void hello(int_t val);
//   25        $display("hello world %d", val);
//   26      endfunction
//   27    endclass
//   28
//   29    Hello obj;
//   30
//   31    initial begin
//   32      obj = new;
//   33      obj.hello();
//   34    end
//   35  endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26.3: type declarations of an interface class are inherited by an
//     interface class that extends it, but not by a class that implements
//     it. Inside Hello, the bare name 'int_t' (line 24) is therefore not
//     visible: no int_t is declared in Hello, in class_tb or in the
//     compilation unit, so it names no type and shall be an error. Writing
//     'ihello::int_t' would have been legal.
//   - Sec 13.5, 13.5.3: 'obj.hello()' (line 33) passes no argument for the
//     formal val, which has no default value, which is an error.
//
// Checked:
//   - The undefined type int_t on line 24 is reported (UnsupportedTypespec,
//     "Unknown or undefined type").
//   - The missing argument for val in the call on line 33 is reported
//     (CompMissingArgument, "Missing argument for formal").
//   - Inside ihello, int_t is visible: ihello declares the typedef int_t
//     (aliasing int), and its prototype hello(int_t val) uses it.
//   - Hello implements exactly ihello and declares no typedef; the type
//     'int_t' of Hello's argument val does not resolve to ihello's typedef.
//   - The call 'obj.hello()' is a method call on obj bound to Hello's hello,
//     with no argument written.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/implements.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class TypeAccessImplementsInvalidTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.3--type_access_implements_invalid.hlc"}); }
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

  // The typedef int_t declared in ihello (line 19).
  static const hldb::Typedef *getIntT() {
    const hldb::ClassDefn *const ihello = getClass("ihello");
    if (ihello == nullptr) return nullptr;
    return hldb::findByName<hldb::Typedef>("int_t", ihello->getTypedefs());
  }

  // Hello's implementation of hello (lines 24-26).
  static const hldb::Function *getHelloMethod() {
    const hldb::ClassDefn *const cls = getClass("Hello");
    if (cls == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>("hello", cls->getMethods());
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

// Line 24: 'int_t' is not visible in Hello (Sec 8.26.3).
TEST_F(TypeAccessImplementsInvalidTest, ReportsUndefinedTypeIntT) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "int_t", 24), nullptr)
      << "Sec 8.26.3: ihello's typedef int_t is not inherited by 'class Hello implements ihello', so the bare "
         "'int_t' on line 24 names no type";
}

// Line 33: 'obj.hello()' omits the argument for val, which has no default (Sec 13.5.3).
TEST_F(TypeAccessImplementsInvalidTest, ReportsMissingArgumentVal) {
  EXPECT_NE(findEvent(EventType::CompMissingArgument, "val", 33), nullptr)
      << "Sec 13.5.3: the formal val has no default value, so obj.hello() needs an argument";
}

// Lines 18-20: inside ihello, int_t is its own typedef and is visible.
TEST_F(TypeAccessImplementsInvalidTest, IhelloPrototypeUsesOwnTypedef) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr) << "interface class 'ihello' not found";
  EXPECT_TRUE(ihello->getIsInterfaceClass());

  const hldb::Typedef *const intT = getIntT();
  ASSERT_NE(intT, nullptr) << "typedef 'int_t' not found in ihello";
  ASSERT_NE(intT->getAlias(), nullptr);
  EXPECT_NE(intT->getAlias()->getActual<hldb::IntTypespec>(), nullptr) << "int_t aliases int";

  const hldb::FunctionDecl *const hello = hldb::findByName<hldb::FunctionDecl>("hello", ihello->getTaskFuncDecls());
  ASSERT_NE(hello, nullptr) << "function prototype 'hello' not found";
  EXPECT_TRUE(hello->getPure()) << "Sec 8.21: declared 'pure'";
  ASSERT_NE(hello->getIODecls(), nullptr);
  ASSERT_EQ(hello->getIODecls()->size(), 1u);
  const hldb::IODecl *const val = hello->getIODecls()->at(0);
  EXPECT_EQ(val->getName(), std::string_view("val"));
  ASSERT_NE(val->getTypespec(), nullptr);
  const hldb::TypedefTypespec *const type = val->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getTypedef(), intT);
}

// Line 23: 'class Hello implements ihello;' -- the implements relation itself is legal.
TEST_F(TypeAccessImplementsInvalidTest, HelloImplementsIhelloWithoutTypedefs) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr) << "class 'Hello' not found";
  EXPECT_FALSE(hello->getIsInterfaceClass());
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

// Line 24: the argument type 'int_t' must not bind to ihello's typedef (Sec 8.26.3).
TEST_F(TypeAccessImplementsInvalidTest, HelloArgumentTypeIsNotIhelloTypedef) {
  const hldb::Function *const hello = getHelloMethod();
  ASSERT_NE(hello, nullptr) << "method 'hello' with a body not found in Hello";
  ASSERT_NE(hello->getIODecls(), nullptr);
  ASSERT_EQ(hello->getIODecls()->size(), 1u);
  const hldb::IODecl *const val = hello->getIODecls()->at(0);
  EXPECT_EQ(val->getName(), std::string_view("val"));
  ASSERT_NE(val->getTypespec(), nullptr) << "'int_t val' writes a type name";
  EXPECT_EQ(val->getTypespec()->getName(), std::string_view("int_t"));
  const hldb::TypedefTypespec *const type = val->getTypespec()->getActual<hldb::TypedefTypespec>();
  ASSERT_NE(getIntT(), nullptr);
  EXPECT_TRUE((type == nullptr) || (type->getTypedef() != getIntT()))
      << "ihello's int_t is not visible in Hello; only 'ihello::int_t' names it";
}

// Line 33: 'obj.hello();' resolves to Hello's hello, with no argument written.
TEST_F(TypeAccessImplementsInvalidTest, CallBindsToHelloWithoutArgument) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr) << "initial begin ... end not found";
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);
  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(call, nullptr) << "statement 2 is the method call 'obj.hello();'";
  EXPECT_EQ(call->getName(), std::string_view("hello"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("obj"));
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(prefix->getActual(), hldb::findByName<hldb::Variable>("obj", top->getVariables()));
  ASSERT_NE(getHelloMethod(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getHelloMethod());
  EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty()) << "no argument is written";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
