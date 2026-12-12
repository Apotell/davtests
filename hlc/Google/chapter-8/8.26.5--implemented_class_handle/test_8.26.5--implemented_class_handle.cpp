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

// Tests for 8.26.5--implemented_class_handle.sv (legal):
//
//   module class_tb ();
//     interface class ihello;
//       pure virtual function void hello();
//     endclass
//
//     class Hello implements ihello;
//       virtual function void hello();
//         $display("hello world");
//       endfunction
//     endclass
//
//     Hello obj;
//     ihello iobj;
//
//     initial begin
//       obj = new;
//       iobj = obj;
//     end
//   endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26: 'interface class' declares an interface class holding pure virtual method
//     prototypes. Sec 8.26.2: a class implements an interface class with 'implements'.
//   - Sec 8.26.5: an object handle can be assigned to a variable of an interface class type that
//     the object's class implements.
//
// Checked:
//   - the file compiles without errors;
//   - ihello is an interface class with the pure virtual method hello; Hello is not an interface
//     class, implements ihello and defines the virtual method hello;
//   - the module variables obj and iobj are typed by Hello and ihello;
//   - the initial block holds two statements in order: 'obj = new' and 'iobj = obj', the latter
//     referencing the variables iobj and obj.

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
#include <hldb/implements.h>
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/task_func.h>
#include <hldb/task_func_decl.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class ImplementedClassHandleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.5--implemented_class_handle.hlc"}); }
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

  static const hldb::Variable *getModuleVariable(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByName<hldb::Variable>(name, top->getVariables());
  }

  // The class a variable's declared type names, looking through any typedef.
  static const hldb::ClassDefn *getVariableClass(const hldb::Variable *variable) {
    const hldb::ClassTypespec *const ct = hldb::getTypedefTarget<hldb::ClassTypespec>(variable);
    return (ct == nullptr) ? nullptr : ct->getClassDefn();
  }

  static bool isPureVirtualMethod(const hldb::Any *method) {
    if (method == nullptr) return false;
    if (const hldb::TaskFuncDecl *const prototype = any_cast<hldb::TaskFuncDecl>(method)) {
      return prototype->getPure() && prototype->getVirtual();
    }
    if (const hldb::TaskFunc *const body = any_cast<hldb::TaskFunc>(method)) {
      return body->getPure() && body->getVirtual();
    }
    return false;
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (const hldb::Initial *const initial = any_cast<hldb::Initial>(process)) {
        return initial->getStmt<hldb::Begin>();
      }
    }
    return nullptr;
  }

  static const hldb::Any *getInitialStmt(size_t index) {
    const hldb::Begin *const begin = getInitialBegin();
    if ((begin == nullptr) || (begin->getStmts() == nullptr) || (begin->getStmts()->size() <= index)) return nullptr;
    return begin->getStmts()->at(index);
  }
};

TEST_F(ImplementedClassHandleTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ImplementedClassHandleTest, IhelloIsInterfaceClassWithPureVirtualHello) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: ihello is declared 'interface class'";
  EXPECT_TRUE(isPureVirtualMethod(hldb::getDeclaredMethod(ihello, "hello")))
      << "Sec 8.26: 'pure virtual function void hello();' is a pure virtual method of ihello";
}

TEST_F(ImplementedClassHandleTest, HelloImplementsIhello) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  EXPECT_FALSE(hello->getIsInterfaceClass()) << "Sec 8.26.2: Hello is a class that implements an interface class";
  EXPECT_EQ(hello->getExtends(), nullptr) << "Hello has no 'extends' clause";

  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: 'implements ihello' is written";
  ASSERT_NE(implements->getClassTypespecs(), nullptr);
  ASSERT_EQ(implements->getClassTypespecs()->size(), 1u);
  const hldb::RefTypespec *const ref = implements->getClassTypespecs()->front();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("ihello"));
  const hldb::ClassTypespec *const ct = hldb::getTypedefTarget<hldb::ClassTypespec>(ref);
  ASSERT_NE(ct, nullptr) << "the implemented type should resolve to a class";
  EXPECT_EQ(ct->getClassDefn(), getClass("ihello"));
}

TEST_F(ImplementedClassHandleTest, HelloDefinesVirtualHello) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  const hldb::Function *const helloMethod = hldb::findByName<hldb::Function>("hello", hello->getMethods());
  ASSERT_NE(helloMethod, nullptr) << "Hello defines 'virtual function void hello()'";
  EXPECT_TRUE(helloMethod->getVirtual());
  EXPECT_FALSE(helloMethod->getPure()) << "Hello's hello has a body";
}

TEST_F(ImplementedClassHandleTest, VariableObjIsTypedHello) {
  const hldb::Variable *const obj = getModuleVariable("obj");
  ASSERT_NE(obj, nullptr);
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  EXPECT_EQ(getVariableClass(obj), hello) << "'Hello obj;' declares a handle of class Hello";
}

TEST_F(ImplementedClassHandleTest, VariableIobjIsTypedIhello) {
  const hldb::Variable *const iobj = getModuleVariable("iobj");
  ASSERT_NE(iobj, nullptr);
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_EQ(getVariableClass(iobj), ihello) << "Sec 8.26.5: 'ihello iobj;' declares an interface class handle";
}

TEST_F(ImplementedClassHandleTest, InitialBlockHasTwoStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 2u);
}

TEST_F(ImplementedClassHandleTest, FirstStatementConstructsObj) {
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(getInitialStmt(0));
  ASSERT_NE(assign, nullptr) << "statement 0 is 'obj = new;'";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("obj"));
  EXPECT_EQ(lhs->getActual(), getModuleVariable("obj"));
  const hldb::MethodFuncCall *const newCall = assign->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(newCall, nullptr) << "Sec 8.7: 'new' constructs an object of the class of obj";
  EXPECT_EQ(newCall->getName(), std::string_view("new"));
}

TEST_F(ImplementedClassHandleTest, SecondStatementAssignsObjToIobj) {
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(getInitialStmt(1));
  ASSERT_NE(assign, nullptr) << "statement 1 is 'iobj = obj;'";
  EXPECT_TRUE(assign->getBlocking());
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("iobj"));
  EXPECT_EQ(lhs->getActual(), getModuleVariable("iobj"));
  const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr) << "Sec 8.26.5: a Hello handle is assigned to an ihello variable";
  EXPECT_EQ(rhs->getName(), std::string_view("obj"));
  EXPECT_EQ(rhs->getActual(), getModuleVariable("obj"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
