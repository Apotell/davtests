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

// Tests for 8.22--dynamic_method_lookup.sv (tags: 8.22)
//   module class_tb ();
//     virtual class base_cls;
//       pure virtual function void print();
//     endclass
//
//     class a_cls extends base_cls;
//       virtual function void print();
//         $display("a");
//       endfunction
//     endclass
//
//     class b_cls extends base_cls;
//       virtual function void print();
//         $display("b");
//       endfunction
//     endclass
//
//     class c_cls extends base_cls;
//       virtual function void print();
//         $display("c");
//       endfunction
//     endclass
//
//     base_cls arr[3];
//     a_cls a;
//     b_cls b;
//     c_cls c;
//
//     initial begin
//       a = new;
//       b = new;
//       c = new;
//       arr[0] = a;
//       arr[1] = b;
//       arr[2] = c;
//
//       arr[0].print();
//       arr[1].print();
//       arr[2].print();
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.22 (Polymorphism: dynamic method lookup): an array of base-class handles
// may hold objects of different derived classes; calling a virtual method through such a handle
// runs the implementation of the object's actual class. Sec 8.21: base_cls is abstract and its
// 'print' is a pure virtual prototype that each derived class implements. Statically, a call
// 'arr[i].print()' names the method declared by the element type, base_cls.
//
// Checked:
//   - base_cls is a virtual (abstract) class whose 'print' is a pure virtual function prototype
//     returning void, with no implementation
//   - a_cls, b_cls, c_cls are non-abstract, each extends base_cls (and is listed among its derived
//     classes), and each implements 'print' as a virtual, non-pure void function displaying its
//     own letter
//   - 'arr' is an unpacked array of 3 base_cls handles; a, b, c are a_cls, b_cls, c_cls handles
//   - the initial block: 9 statements; 'arr[i] = x' stores each derived handle into an element
//     of arr; each 'arr[i].print()' is a method call on element i of arr naming base_cls::print
//   - the file compiles without errors

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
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
#include <hldb/select.h>
#include <hldb/sys_task_call.h>
#include <hldb/var_select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string>

namespace hlc {

class DynamicMethodLookupTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.22--dynamic_method_lookup.hlc"}); }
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

  // Checks `select` is element `index` of the module variable 'arr': a select whose prefix binds to
  // 'arr' and whose index is the constant `index`.
  static void checkArrElement(const hldb::Any *select, int index) {
    ASSERT_NE(select, nullptr);
    const hldb::Select *const sel = any_cast<hldb::Select>(select);
    ASSERT_NE(sel, nullptr) << "'arr[" << index << "]' should be a select of an element of 'arr'";
    const hldb::RefObj *const prefix = sel->getPrefix<hldb::RefObj>();
    ASSERT_NE(prefix, nullptr);
    EXPECT_EQ(prefix->getName(), std::string_view("arr"));
    EXPECT_EQ(prefix->getActual(), getModuleVariable("arr"));
    const hldb::Constant *idx = nullptr;
    if (const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(sel)) {
      idx = bs->getIndex<hldb::Constant>();
    } else if (const hldb::VarSelect *const vs = any_cast<hldb::VarSelect>(sel)) {
      idx = vs->getIndex<hldb::Constant>();
    }
    ASSERT_NE(idx, nullptr) << "the index of 'arr[" << index << "]' is a constant";
    EXPECT_EQ(idx->getDecompile(), std::string_view(std::to_string(index)));
  }

  // Checks a derived class: non-abstract, extends base_cls, implements print() displaying `letter`.
  static void checkDerived(std::string_view defName, std::string_view letter) {
    const hldb::ClassDefn *const base = getClass("base_cls");
    const hldb::ClassDefn *const cls = getClass(defName);
    ASSERT_NE(base, nullptr);
    ASSERT_NE(cls, nullptr) << "class '" << defName << "' not found";
    EXPECT_FALSE(cls->getVirtual()) << defName << " is not declared 'virtual class'";
    EXPECT_EQ(hldb::getBaseClass(cls), base);
    EXPECT_EQ(hldb::findByDefName<hldb::ClassDefn>(defName, base->getDerivedClasses()), cls);

    const hldb::Function *const print = hldb::findByName<hldb::Function>("print", cls->getMethods());
    ASSERT_NE(print, nullptr) << defName << " should implement print() with a body (Sec 8.21)";
    EXPECT_TRUE(print->getMethod());
    EXPECT_TRUE(print->getVirtual());
    EXPECT_FALSE(print->getPure());
    EXPECT_TRUE((print->getIODecls() == nullptr) || print->getIODecls()->empty());
    ASSERT_NE(print->getReturn(), nullptr);
    ASSERT_NE(print->getReturn()->getActual(), nullptr);
    EXPECT_EQ(print->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);

    const hldb::SysTaskCall *const display = print->getStmt<hldb::SysTaskCall>();
    ASSERT_NE(display, nullptr);
    EXPECT_EQ(display->getName(), std::string_view("$display"));
    ASSERT_NE(display->getArguments(), nullptr);
    ASSERT_EQ(display->getArguments()->size(), 1u);
    const hldb::Constant *const text = display->getArguments()->at(0)->getHighConn<hldb::Constant>();
    ASSERT_NE(text, nullptr);
    EXPECT_EQ(text->getConstType(), vpiStringConst);
    EXPECT_EQ(text->getDecompile(), letter);
  }

  // Checks a handle variable is declared with class type `defName`.
  static void checkHandle(std::string_view name, std::string_view defName) {
    const hldb::Variable *const var = getModuleVariable(name);
    ASSERT_NE(var, nullptr) << "variable '" << name << "' not found";
    const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(var);
    ASSERT_NE(ts, nullptr);
    EXPECT_EQ(ts->getClassDefn(), getClass(defName));
  }
};

// --- classes ------------------------------------------------------------------------------

TEST_F(DynamicMethodLookupTest, BaseClsIsAbstractWithPurePrint) {
  const hldb::ClassDefn *const base = getClass("base_cls");
  ASSERT_NE(base, nullptr);
  EXPECT_TRUE(base->getVirtual()) << "base_cls is declared 'virtual class' (Sec 8.21)";
  const hldb::FunctionDecl *const proto = getBasePrototype();
  ASSERT_NE(proto, nullptr) << "'pure virtual function void print();' should be a function prototype of base_cls";
  EXPECT_TRUE(proto->getMethod());
  EXPECT_TRUE(proto->getVirtual());
  EXPECT_TRUE(proto->getPure());
  EXPECT_EQ(proto->getTaskFunc(), nullptr) << "a pure virtual method has no body (Sec 8.21)";
  EXPECT_EQ(hldb::findByName<hldb::Function>("print", base->getMethods()), nullptr);
  ASSERT_NE(proto->getReturn(), nullptr);
  ASSERT_NE(proto->getReturn()->getActual(), nullptr);
  EXPECT_EQ(proto->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);
}

TEST_F(DynamicMethodLookupTest, ACls) { checkDerived("a_cls", std::string_view("\"a\"")); }

TEST_F(DynamicMethodLookupTest, BCls) { checkDerived("b_cls", std::string_view("\"b\"")); }

TEST_F(DynamicMethodLookupTest, CCls) { checkDerived("c_cls", std::string_view("\"c\"")); }

// --- module variables ---------------------------------------------------------------------------

TEST_F(DynamicMethodLookupTest, ArrIsUnpackedArrayOfBaseClsHandles) {
  const hldb::Variable *const arr = getModuleVariable("arr");
  ASSERT_NE(arr, nullptr);
  const hldb::ArrayTypespec *const ts = hldb::getTypespec<hldb::ArrayTypespec>(arr);
  ASSERT_NE(ts, nullptr) << "'base_cls arr[3]' is an unpacked array";
  EXPECT_EQ(ts->getArrayType(), vpiStaticArray);
  EXPECT_NE(ts->getRange(), nullptr) << "'[3]' is the unpacked dimension of 'arr'";
  const hldb::ClassTypespec *const elem = hldb::getElemTypespec<hldb::ClassTypespec>(ts);
  ASSERT_NE(elem, nullptr) << "the element type of 'arr' is the class base_cls";
  EXPECT_EQ(elem->getClassDefn(), getClass("base_cls"));
}

TEST_F(DynamicMethodLookupTest, DerivedHandles) {
  checkHandle("a", "a_cls");
  checkHandle("b", "b_cls");
  checkHandle("c", "c_cls");
}

// --- initial block ------------------------------------------------------------------------------

TEST_F(DynamicMethodLookupTest, InitialBlockHasNineStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 9u);
}

TEST_F(DynamicMethodLookupTest, DerivedHandlesStoredInBaseArray) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_GE(begin->getStmts()->size(), 6u);
  const std::string_view handles[3] = {"a", "b", "c"};
  for (int i = 0; i < 3; ++i) {
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(3 + i));
    ASSERT_NE(assign, nullptr) << "statement " << (3 + i) << " should be 'arr[" << i << "] = " << handles[i] << ";'";
    checkArrElement(assign->getLhs(), i);
    const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
    ASSERT_NE(rhs, nullptr);
    EXPECT_EQ(rhs->getName(), handles[i]);
    EXPECT_EQ(rhs->getActual(), getModuleVariable(handles[i]));
  }
}

TEST_F(DynamicMethodLookupTest, PrintCallsNameBasePrototype) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_GE(begin->getStmts()->size(), 9u);
  const hldb::FunctionDecl *const proto = getBasePrototype();
  ASSERT_NE(proto, nullptr);
  for (int i = 0; i < 3; ++i) {
    const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(6 + i));
    ASSERT_NE(call, nullptr) << "statement " << (6 + i) << " should be the method call 'arr[" << i << "].print()'";
    EXPECT_EQ(call->getName(), std::string_view("print"));
    EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty());
    checkArrElement(call->getPrefix(), i);
    EXPECT_EQ(call->getTaskFuncDecl(), proto)
        << "the elements of arr are base_cls handles, so 'arr[" << i << "].print()' names base_cls::print";
  }
}

// --- compiler diagnostics ---------------------------------------------------------------------

TEST_F(DynamicMethodLookupTest, CompilerReportsNoErrors) {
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
