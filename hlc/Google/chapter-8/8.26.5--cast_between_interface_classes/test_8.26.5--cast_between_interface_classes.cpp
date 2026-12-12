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

// Tests for 8.26.5--cast_between_interface_classes.sv (legal):
//
//   module class_tb ();
//     interface class ihello;
//       pure virtual function void hello();
//     endclass
//
//     interface class itest;
//       pure virtual function void test();
//     endclass
//
//     class Hello implements ihello, itest;
//       virtual function void hello();
//         $display("hello world");
//       endfunction
//       virtual function void test();
//         $display("test");
//       endfunction
//     endclass
//
//     Hello obj;
//     ihello ih_ref;
//     itest it_ref;
//
//     initial begin
//       obj = new;
//       ih_ref = obj;
//       $cast(it_ref, ih_ref);
//     end
//   endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26: 'interface class' declares an interface class; it holds pure virtual method
//     prototypes. Sec 8.26.2: a class implements interface classes with 'implements'.
//   - Sec 8.26.5: an object handle can be assigned to a variable of an interface class type the
//     object's class implements, and $cast can convert between handles of interface classes the
//     object implements.
//   - Sec 8.16: $cast can be called as a task or as a function; here it is a statement.
//
// Checked:
//   - the file compiles without errors;
//   - ihello and itest are interface classes, each with a pure virtual method prototype; Hello is
//     not an interface class;
//   - Hello's 'implements' list names ihello and itest, each resolving to its class;
//   - Hello declares virtual methods hello and test;
//   - the module variables obj, ih_ref and it_ref are typed by Hello, ihello and itest;
//   - the initial block holds three statements in order: 'obj = new', 'ih_ref = obj' and the call
//     '$cast(it_ref, ih_ref)', whose two arguments, in order, reference it_ref and ih_ref.
//
// Not checked: whether a $cast statement is modeled as a system task or a system function call
// (Sec 8.16 allows either use); the call is checked through its common base, a call with a name and
// arguments.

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
#include <hldb/named_argument.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/task_func.h>
#include <hldb/task_func_decl.h>
#include <hldb/tf_call.h>
#include <hldb/variable.h>

#include <algorithm>
#include <string_view>
#include <vector>

namespace hlc {

class CastBetweenInterfaceClassesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.5--cast_between_interface_classes.hlc"}); }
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

TEST_F(CastBetweenInterfaceClassesTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(CastBetweenInterfaceClassesTest, IhelloIsInterfaceClassWithPureVirtualHello) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: ihello is declared 'interface class'";
  EXPECT_TRUE(isPureVirtualMethod(hldb::getDeclaredMethod(ihello, "hello")))
      << "Sec 8.26: 'pure virtual function void hello();' is a pure virtual method of ihello";
}

TEST_F(CastBetweenInterfaceClassesTest, ItestIsInterfaceClassWithPureVirtualTest) {
  const hldb::ClassDefn *const itest = getClass("itest");
  ASSERT_NE(itest, nullptr);
  EXPECT_TRUE(itest->getIsInterfaceClass()) << "Sec 8.26: itest is declared 'interface class'";
  EXPECT_TRUE(isPureVirtualMethod(hldb::getDeclaredMethod(itest, "test")))
      << "Sec 8.26: 'pure virtual function void test();' is a pure virtual method of itest";
}

TEST_F(CastBetweenInterfaceClassesTest, HelloIsNotInterfaceClass) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  EXPECT_FALSE(hello->getIsInterfaceClass()) << "Sec 8.26.2: Hello is a class that implements interface classes";
  EXPECT_EQ(hello->getExtends(), nullptr) << "Hello has no 'extends' clause";
}

TEST_F(CastBetweenInterfaceClassesTest, HelloImplementsIhelloAndItest) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: 'implements ihello, itest' is written";
  ASSERT_NE(implements->getClassTypespecs(), nullptr);
  ASSERT_EQ(implements->getClassTypespecs()->size(), 2u);

  std::vector<const hldb::ClassDefn *> implemented;
  for (const hldb::RefTypespec *const ref : *implements->getClassTypespecs()) {
    const hldb::ClassTypespec *const ct = hldb::getTypedefTarget<hldb::ClassTypespec>(ref);
    ASSERT_NE(ct, nullptr) << "implemented type '" << ref->getName() << "' should resolve to a class";
    implemented.emplace_back(ct->getClassDefn());
  }
  const hldb::ClassDefn *const ihello = getClass("ihello");
  const hldb::ClassDefn *const itest = getClass("itest");
  ASSERT_NE(ihello, nullptr);
  ASSERT_NE(itest, nullptr);
  EXPECT_NE(std::find(implemented.cbegin(), implemented.cend(), ihello), implemented.cend())
      << "Hello implements ihello";
  EXPECT_NE(std::find(implemented.cbegin(), implemented.cend(), itest), implemented.cend()) << "Hello implements itest";
}

TEST_F(CastBetweenInterfaceClassesTest, HelloDeclaresVirtualHelloAndTest) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  const hldb::Function *const helloMethod = hldb::findByName<hldb::Function>("hello", hello->getMethods());
  ASSERT_NE(helloMethod, nullptr) << "Hello defines 'virtual function void hello()'";
  EXPECT_TRUE(helloMethod->getVirtual());
  EXPECT_FALSE(helloMethod->getPure()) << "Hello's hello has a body";
  const hldb::Function *const testMethod = hldb::findByName<hldb::Function>("test", hello->getMethods());
  ASSERT_NE(testMethod, nullptr) << "Hello defines 'virtual function void test()'";
  EXPECT_TRUE(testMethod->getVirtual());
  EXPECT_FALSE(testMethod->getPure()) << "Hello's test has a body";
}

TEST_F(CastBetweenInterfaceClassesTest, VariableObjIsTypedHello) {
  const hldb::Variable *const obj = getModuleVariable("obj");
  ASSERT_NE(obj, nullptr);
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  EXPECT_EQ(getVariableClass(obj), hello) << "'Hello obj;' declares a handle of class Hello";
}

TEST_F(CastBetweenInterfaceClassesTest, VariableIhRefIsTypedIhello) {
  const hldb::Variable *const ihRef = getModuleVariable("ih_ref");
  ASSERT_NE(ihRef, nullptr);
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_EQ(getVariableClass(ihRef), ihello) << "Sec 8.26.5: 'ihello ih_ref;' declares an interface class handle";
}

TEST_F(CastBetweenInterfaceClassesTest, VariableItRefIsTypedItest) {
  const hldb::Variable *const itRef = getModuleVariable("it_ref");
  ASSERT_NE(itRef, nullptr);
  const hldb::ClassDefn *const itest = getClass("itest");
  ASSERT_NE(itest, nullptr);
  EXPECT_EQ(getVariableClass(itRef), itest) << "Sec 8.26.5: 'itest it_ref;' declares an interface class handle";
}

TEST_F(CastBetweenInterfaceClassesTest, InitialBlockHasThreeStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 3u);
}

TEST_F(CastBetweenInterfaceClassesTest, FirstStatementConstructsObj) {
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

TEST_F(CastBetweenInterfaceClassesTest, SecondStatementAssignsObjToIhRef) {
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(getInitialStmt(1));
  ASSERT_NE(assign, nullptr) << "statement 1 is 'ih_ref = obj;'";
  EXPECT_TRUE(assign->getBlocking());
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("ih_ref"));
  EXPECT_EQ(lhs->getActual(), getModuleVariable("ih_ref"));
  const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr) << "Sec 8.26.5: a Hello handle is assigned to an ihello variable";
  EXPECT_EQ(rhs->getName(), std::string_view("obj"));
  EXPECT_EQ(rhs->getActual(), getModuleVariable("obj"));
}

TEST_F(CastBetweenInterfaceClassesTest, ThirdStatementCastsIhRefToItRef) {
  const hldb::TFCall *const cast = any_cast<hldb::TFCall>(getInitialStmt(2));
  ASSERT_NE(cast, nullptr) << "statement 2 is the call '$cast(it_ref, ih_ref);'";
  EXPECT_EQ(cast->getName(), std::string_view("$cast"));
  ASSERT_NE(cast->getArguments(), nullptr);
  ASSERT_EQ(cast->getArguments()->size(), 2u) << "Sec 8.16: $cast(dest_var, source_exp)";

  const hldb::NamedArgument *const dest = cast->getArguments()->at(0);
  ASSERT_NE(dest, nullptr);
  const hldb::RefObj *const destRef = dest->getHighConn<hldb::RefObj>();
  ASSERT_NE(destRef, nullptr);
  EXPECT_EQ(destRef->getName(), std::string_view("it_ref"));
  EXPECT_EQ(destRef->getActual(), getModuleVariable("it_ref")) << "the destination is the itest handle";

  const hldb::NamedArgument *const source = cast->getArguments()->at(1);
  ASSERT_NE(source, nullptr);
  const hldb::RefObj *const sourceRef = source->getHighConn<hldb::RefObj>();
  ASSERT_NE(sourceRef, nullptr);
  EXPECT_EQ(sourceRef->getName(), std::string_view("ih_ref"));
  EXPECT_EQ(sourceRef->getActual(), getModuleVariable("ih_ref")) << "the source is the ihello handle";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
