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

// Tests for 8.26.6.1--name_conflict_resolved.sv (tags: 8.26.6.1)
//   16  module class_tb ();
//   17    interface class ihello;
//   18      pure virtual function void hello();
//   19    endclass
//   21    interface class itest;
//   22      pure virtual function void hello();
//   23    endclass
//   25    class Hello implements ihello, itest;
//   26      virtual function void hello();
//   27        $display(":assert:(True)");
//   28      endfunction
//   29    endclass
//   31    Hello obj;
//   33    initial begin
//   34      obj = new;
//   35      obj.hello();
//   36    end
//   37  endmodule
//
// IEEE 1800-2023 Sec 8.26 (interface classes), 8.26.2 ('implements'), 8.26.6.1 (method name
// conflicts): ihello and itest both declare a method named hello with the same prototype. A class
// implementing both resolves the conflict with a single implementation that is a valid virtual
// method override (Sec 8.20) of both prototypes, so the file is legal.
//
// Checked:
//   - ihello and itest are interface classes, each with exactly one method prototype hello:
//     a pure virtual class method returning void, with no arguments (Sec 8.21, 8.26).
//   - Hello is a non-interface, non-virtual class; it implements ihello then itest, in source
//     order, and extends nothing.
//   - Hello declares hello once, with a body: a virtual (Sec 8.20) non-pure class method returning
//     void, with no arguments.
//   - obj is a Hello handle; 'obj.hello()' binds to Hello's hello.
//   - The file compiles without errors.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/implements.h>
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class NameConflictResolvedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.6.1--name_conflict_resolved.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }

  // Checks the single prototype 'pure virtual function void hello();' of an interface class.
  static void checkHelloPrototype(std::string_view className) {
    const hldb::ClassDefn *const iface = getClass(className);
    ASSERT_NE(iface, nullptr) << "interface class '" << className << "' not found";
    EXPECT_TRUE(iface->getIsInterfaceClass()) << className << " is declared 'interface class' (Sec 8.26)";
    EXPECT_EQ(iface->getClassType(), vpiUserDefinedClass);
    EXPECT_EQ(iface->getExtends(), nullptr) << className << " extends nothing";
    EXPECT_EQ(iface->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
    EXPECT_TRUE(iface->getMethods() == nullptr || iface->getMethods()->empty())
        << "Sec 8.26: an interface class holds only pure virtual prototypes, no method bodies";
    ASSERT_NE(iface->getTaskFuncDecls(), nullptr);
    EXPECT_EQ(iface->getTaskFuncDecls()->size(), 1u);

    const hldb::FunctionDecl *const hello = hldb::findByName<hldb::FunctionDecl>("hello", iface->getTaskFuncDecls());
    ASSERT_NE(hello, nullptr) << className << " declares the function prototype 'hello'";
    EXPECT_TRUE(hello->getMethod()) << "hello is declared in the body of " << className;
    EXPECT_TRUE(hello->getVirtual()) << "Sec 8.26: hello is declared 'pure virtual'";
    EXPECT_TRUE(hello->getPure()) << "Sec 8.21: hello is declared 'pure virtual'";
    EXPECT_TRUE(hello->getIODecls() == nullptr || hello->getIODecls()->empty()) << "'hello()' has no arguments";
    ASSERT_NE(hello->getReturn(), nullptr);
    ASSERT_NE(hello->getReturn()->getActual(), nullptr);
    EXPECT_EQ(hello->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec)
        << "hello is declared 'function void'";
  }
};

TEST_F(NameConflictResolvedTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(NameConflictResolvedTest, IHelloDeclaresPureVirtualVoidHello) { checkHelloPrototype("ihello"); }

TEST_F(NameConflictResolvedTest, ITestDeclaresPureVirtualVoidHello) { checkHelloPrototype("itest"); }

// Line 25: 'class Hello implements ihello, itest;' -- an ordinary class whose implements list
// names ihello then itest (Sec 8.26.2); the order is the order written.
TEST_F(NameConflictResolvedTest, HelloImplementsIHelloThenITest) {
  const hldb::ClassDefn *const helloClass = getClass("Hello");
  ASSERT_NE(helloClass, nullptr);
  EXPECT_FALSE(helloClass->getIsInterfaceClass()) << "Hello is declared 'class', not 'interface class'";
  EXPECT_FALSE(helloClass->getVirtual()) << "Hello is not declared 'virtual class'";
  EXPECT_EQ(helloClass->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(helloClass->getExtends(), nullptr) << "Hello has no 'extends' clause";

  const hldb::Implements *const implements = helloClass->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: Hello implements ihello and itest";
  const hldb::RefTypespecCollection *const bases = implements->getClassTypespecs();
  ASSERT_NE(bases, nullptr);
  ASSERT_EQ(bases->size(), 2u);

  const std::string_view expected[2] = {"ihello", "itest"};
  for (size_t index = 0; index < 2; ++index) {
    const hldb::ClassTypespec *const typespec = hldb::getActual<hldb::ClassTypespec>(bases->at(index));
    ASSERT_NE(typespec, nullptr) << "implemented class " << index << " is a class type";
    EXPECT_EQ(typespec->getDefName(), expected[index]);
    EXPECT_EQ(typespec->getClassDefn(), getClass(expected[index]));
  }
}

// Lines 26-28: one implementation of hello resolves the name conflict (Sec 8.26.6.1).
TEST_F(NameConflictResolvedTest, HelloImplementsHelloOnce) {
  const hldb::ClassDefn *const helloClass = getClass("Hello");
  ASSERT_NE(helloClass, nullptr);
  ASSERT_NE(helloClass->getMethods(), nullptr);
  EXPECT_EQ(helloClass->getMethods()->size(), 1u) << "Hello declares exactly one method";

  const hldb::Function *const hello = hldb::findByName<hldb::Function>("hello", helloClass->getMethods());
  ASSERT_NE(hello, nullptr) << "Hello implements the function 'hello'";
  EXPECT_TRUE(hello->getMethod()) << "hello is declared in the body of Hello";
  EXPECT_TRUE(hello->getVirtual()) << "Sec 8.20: hello is declared 'virtual'";
  EXPECT_FALSE(hello->getPure()) << "hello has an implementation";
  EXPECT_NE(hello->getStmt(), nullptr) << "hello has a body";
  EXPECT_TRUE(hello->getIODecls() == nullptr || hello->getIODecls()->empty()) << "'hello()' has no arguments";
  ASSERT_NE(hello->getReturn(), nullptr);
  ASSERT_NE(hello->getReturn()->getActual(), nullptr);
  EXPECT_EQ(hello->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec)
      << "hello is declared 'function void', matching both prototypes";
}

// Line 31: 'Hello obj;' is a handle of class Hello.
TEST_F(NameConflictResolvedTest, ObjIsHelloHandle) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const obj = hldb::findByName<hldb::Variable>("obj", top->getVariables());
  ASSERT_NE(obj, nullptr);
  const hldb::ClassTypespec *const typespec = hldb::getTypespec<hldb::ClassTypespec>(obj);
  ASSERT_NE(typespec, nullptr) << "obj is declared with a class type";
  EXPECT_EQ(typespec->getClassDefn(), getClass("Hello"));
}

// Lines 33-36: 'obj = new;' then 'obj.hello();', which calls Hello's implementation.
TEST_F(NameConflictResolvedTest, CallBindsToHelloImplementation) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::Begin *const begin = initial->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);

  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(call, nullptr) << "statement 2 is the method call 'obj.hello()'";
  EXPECT_EQ(call->getName(), std::string_view("hello"));
  const hldb::ClassDefn *const helloClass = getClass("Hello");
  ASSERT_NE(helloClass, nullptr);
  const hldb::Function *const hello = hldb::findByName<hldb::Function>("hello", helloClass->getMethods());
  ASSERT_NE(hello, nullptr);
  EXPECT_EQ(call->getTaskFunc(), hello) << "obj.hello() calls the implementation in Hello";
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("obj"));
  EXPECT_EQ(prefix->getActual(), hldb::findByName<hldb::Variable>("obj", top->getVariables()));
}

TEST_F(NameConflictResolvedTest, CompilesWithoutErrors) {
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
