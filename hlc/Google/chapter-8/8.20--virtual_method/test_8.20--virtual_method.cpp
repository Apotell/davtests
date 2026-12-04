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

// Tests for 8.20--virtual_method.sv (tags: 8.20)
//   module class_tb ();
//     class super_cls;
//       int a = 1;
//       virtual function void print();
//         $display("super_cls::a: %d", a);
//       endfunction
//     endclass
//
//     class test_cls extends super_cls;
//       int a = 2;
//       virtual function void print();
//         $display("test_cls::a: %d", a);
//       endfunction
//     endclass
//
//     test_cls test_obj;
//     super_cls super_obj;
//
//     initial begin
//       test_obj = new;
//       super_obj = new;
//
//       test_obj.print();
//       super_obj.print();
//
//       super_obj = test_obj;
//
//       test_obj.print();
//       super_obj.print();
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.20 (Virtual methods): a method declared 'virtual' in a base class may be
// overridden in a derived class by a method of the same name and prototype. Sec 8.14 (Overridden
// members): a property of the same name in a derived class hides the base's, and an unqualified
// name inside a method refers to the property of the method's own class, and a derived-class
// handle may be assigned to a base-class variable. A method call 'h.m()' names the method 'm' as
// declared by the class type of 'h' (Sec 8.20 explains that the implementation actually run is
// selected at run time; statically, the call refers to the declared type's method).
//
// Checked:
//   - super_cls and test_cls are non-virtual (concrete) classes; test_cls extends super_cls and is
//     listed among super_cls's derived classes
//   - each class declares its own property 'a' (initializers 1 and 2) and its own method 'print',
//     a function returning void, flagged as a virtual class method, with a body (not pure)
//   - inside each print(), the '$display' argument 'a' binds to its own class's 'a'
//   - module variables test_obj / super_obj are typed test_cls / super_cls
//   - the initial block: 7 statements; each 'x.print()' is a method function call whose prefix
//     binds to the variable and whose method is the print() of that variable's declared class
//   - 'super_obj = test_obj;' assigns the derived handle to the base variable
//   - the file compiles without errors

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
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

namespace hlc {

class VirtualMethodTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.20--virtual_method.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view defName) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(defName, top->getClassDefns());
  }

  static const hldb::Function *getPrint(const hldb::ClassDefn *cls) {
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Function>("print", cls->getMethods());
  }

  static const hldb::Variable *getModuleVariable(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, top->getVariables());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || (top->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    return (init == nullptr) ? nullptr : init->getStmt<hldb::Begin>();
  }

  // Checks a class's 'print' method: a virtual, non-pure function returning void whose body
  // '$display("<text>", a)' reads the class's own property 'a'.
  static void checkPrint(const hldb::ClassDefn *cls, std::string_view text) {
    ASSERT_NE(cls, nullptr);
    const hldb::Function *const print = getPrint(cls);
    ASSERT_NE(print, nullptr) << "'print' should be a method with a body of " << cls->getDefName();
    EXPECT_TRUE(print->getMethod());
    EXPECT_TRUE(print->getVirtual()) << "'print' is declared 'virtual' (Sec 8.20)";
    EXPECT_FALSE(print->getPure()) << "'print' has an implementation; it is not a pure virtual method";
    ASSERT_NE(print->getReturn(), nullptr);
    ASSERT_NE(print->getReturn()->getActual(), nullptr);
    EXPECT_EQ(print->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);

    const hldb::SysTaskCall *const display = print->getStmt<hldb::SysTaskCall>();
    ASSERT_NE(display, nullptr) << "the body of print() is a single '$display(...)' call";
    EXPECT_EQ(display->getName(), std::string_view("$display"));
    ASSERT_NE(display->getArguments(), nullptr);
    ASSERT_EQ(display->getArguments()->size(), 2u);
    const hldb::Constant *const format = display->getArguments()->at(0)->getHighConn<hldb::Constant>();
    ASSERT_NE(format, nullptr);
    EXPECT_EQ(format->getDecompile(), text);
    const hldb::RefObj *const a = display->getArguments()->at(1)->getHighConn<hldb::RefObj>();
    ASSERT_NE(a, nullptr);
    EXPECT_EQ(a->getName(), std::string_view("a"));
    const hldb::Variable *const own = hldb::findByName<hldb::Variable>("a", cls->getVariables());
    ASSERT_NE(own, nullptr);
    EXPECT_EQ(a->getActual(), own) << "'a' inside " << cls->getDefName()
                                   << "::print refers to that class's own property 'a' (Sec 8.14)";
  }

  // Checks statement `index` of the initial block is '<handle>.print();' calling `cls`'s print().
  static void checkPrintCall(size_t index, std::string_view handle, const hldb::ClassDefn *cls) {
    const hldb::Begin *const begin = getInitialBegin();
    ASSERT_NE(begin, nullptr);
    ASSERT_NE(begin->getStmts(), nullptr);
    ASSERT_GT(begin->getStmts()->size(), index);
    const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(index));
    ASSERT_NE(call, nullptr) << "statement " << index << " should be the method call '" << handle << ".print()'";
    EXPECT_EQ(call->getName(), std::string_view("print"));
    EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty());

    const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
    ASSERT_NE(prefix, nullptr);
    EXPECT_EQ(prefix->getName(), handle);
    EXPECT_EQ(prefix->getActual(), getModuleVariable(handle));

    const hldb::Function *const expected = getPrint(cls);
    ASSERT_NE(expected, nullptr);
    EXPECT_EQ(call->getTaskFunc(), expected) << "'" << handle << ".print()' names print() of the declared class "
                                             << cls->getDefName() << " of '" << handle << "'";
  }

  // Checks statement `index` of the initial block is '<lhs> = <rhs>;' with both sides plain
  // variable references.
  static void checkHandleAssignment(size_t index, std::string_view lhs, std::string_view rhs) {
    const hldb::Begin *const begin = getInitialBegin();
    ASSERT_NE(begin, nullptr);
    ASSERT_NE(begin->getStmts(), nullptr);
    ASSERT_GT(begin->getStmts()->size(), index);
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(index));
    ASSERT_NE(assign, nullptr) << "statement " << index << " should be an assignment";
    EXPECT_TRUE(assign->getBlocking());
    const hldb::RefObj *const lhsRef = assign->getLhs<hldb::RefObj>();
    ASSERT_NE(lhsRef, nullptr);
    EXPECT_EQ(lhsRef->getName(), lhs);
    EXPECT_EQ(lhsRef->getActual(), getModuleVariable(lhs));
    if (rhs.empty()) {
      EXPECT_NE(assign->getRhs(), nullptr) << "'" << lhs << " = new' has a constructor call as right-hand side";
      return;
    }
    const hldb::RefObj *const rhsRef = assign->getRhs<hldb::RefObj>();
    ASSERT_NE(rhsRef, nullptr);
    EXPECT_EQ(rhsRef->getName(), rhs);
    EXPECT_EQ(rhsRef->getActual(), getModuleVariable(rhs));
  }
};

// --- classes ------------------------------------------------------------------------------

TEST_F(VirtualMethodTest, ClassesExistAndAreNotAbstract) {
  const hldb::ClassDefn *const superCls = getClass("super_cls");
  const hldb::ClassDefn *const testCls = getClass("test_cls");
  ASSERT_NE(superCls, nullptr);
  ASSERT_NE(testCls, nullptr);
  EXPECT_FALSE(superCls->getVirtual()) << "super_cls is not declared 'virtual class' (Sec 8.21)";
  EXPECT_FALSE(testCls->getVirtual()) << "test_cls is not declared 'virtual class' (Sec 8.21)";
}

TEST_F(VirtualMethodTest, TestClsExtendsSuperCls) {
  const hldb::ClassDefn *const superCls = getClass("super_cls");
  const hldb::ClassDefn *const testCls = getClass("test_cls");
  ASSERT_NE(superCls, nullptr);
  ASSERT_NE(testCls, nullptr);
  EXPECT_EQ(hldb::getBaseClass(superCls), nullptr) << "super_cls has no 'extends' clause";
  EXPECT_EQ(hldb::getBaseClass(testCls), superCls);
  EXPECT_EQ(hldb::findByDefName<hldb::ClassDefn>("test_cls", superCls->getDerivedClasses()), testCls);
}

TEST_F(VirtualMethodTest, EachClassDeclaresItsOwnPropertyA) {
  const hldb::ClassDefn *const superCls = getClass("super_cls");
  const hldb::ClassDefn *const testCls = getClass("test_cls");
  ASSERT_NE(superCls, nullptr);
  ASSERT_NE(testCls, nullptr);
  const hldb::Variable *const superA = hldb::findByName<hldb::Variable>("a", superCls->getVariables());
  const hldb::Variable *const testA = hldb::findByName<hldb::Variable>("a", testCls->getVariables());
  ASSERT_NE(superA, nullptr);
  ASSERT_NE(testA, nullptr);
  EXPECT_NE(superA, testA) << "test_cls::a is a new property hiding super_cls::a (Sec 8.14)";
  ASSERT_NE(superA->getExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(superA->getExpr<hldb::Constant>()->getDecompile(), std::string_view("1"));
  ASSERT_NE(testA->getExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(testA->getExpr<hldb::Constant>()->getDecompile(), std::string_view("2"));
}

TEST_F(VirtualMethodTest, SuperClsPrintIsVirtualFunction) {
  checkPrint(getClass("super_cls"), std::string_view("\"super_cls::a: %d\""));
}

TEST_F(VirtualMethodTest, TestClsPrintIsVirtualOverride) {
  checkPrint(getClass("test_cls"), std::string_view("\"test_cls::a: %d\""));
  EXPECT_NE(getPrint(getClass("test_cls")), getPrint(getClass("super_cls")))
      << "test_cls declares its own print() overriding super_cls::print (Sec 8.20)";
}

// --- module variables -------------------------------------------------------------------------

TEST_F(VirtualMethodTest, HandleVariablesHaveDeclaredClassTypes) {
  const hldb::Variable *const testObj = getModuleVariable("test_obj");
  const hldb::Variable *const superObj = getModuleVariable("super_obj");
  ASSERT_NE(testObj, nullptr);
  ASSERT_NE(superObj, nullptr);
  const hldb::ClassTypespec *const testTs = hldb::getTypespec<hldb::ClassTypespec>(testObj);
  const hldb::ClassTypespec *const superTs = hldb::getTypespec<hldb::ClassTypespec>(superObj);
  ASSERT_NE(testTs, nullptr);
  ASSERT_NE(superTs, nullptr);
  EXPECT_EQ(testTs->getClassDefn(), getClass("test_cls"));
  EXPECT_EQ(superTs->getClassDefn(), getClass("super_cls"));
}

// --- initial block ------------------------------------------------------------------------------

TEST_F(VirtualMethodTest, InitialBlockHasSevenStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 7u);
}

TEST_F(VirtualMethodTest, HandlesAreConstructed) {
  checkHandleAssignment(0, "test_obj", "");
  checkHandleAssignment(1, "super_obj", "");
}

TEST_F(VirtualMethodTest, CallsBeforeHandleAssignmentNameDeclaredClassMethods) {
  checkPrintCall(2, "test_obj", getClass("test_cls"));
  checkPrintCall(3, "super_obj", getClass("super_cls"));
}

TEST_F(VirtualMethodTest, DerivedHandleAssignedToBaseVariable) { checkHandleAssignment(4, "super_obj", "test_obj"); }

TEST_F(VirtualMethodTest, CallsAfterHandleAssignmentNameDeclaredClassMethods) {
  // 'super_obj' now holds a test_cls object, so test_cls::print runs (Sec 8.20); the call itself
  // still names print() of super_obj's declared class.
  checkPrintCall(5, "test_obj", getClass("test_cls"));
  checkPrintCall(6, "super_obj", getClass("super_cls"));
}

// --- compiler diagnostics ---------------------------------------------------------------------

TEST_F(VirtualMethodTest, CompilerReportsNoErrors) {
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
