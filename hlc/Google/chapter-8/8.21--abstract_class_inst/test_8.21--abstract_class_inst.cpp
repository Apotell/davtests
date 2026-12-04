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

// Tests for 8.21--abstract_class_inst.sv (tags: 8.21; should fail: instantiating abstract class)
//   module class_tb ();
//     virtual class base_cls;
//       pure virtual function void print();
//     endclass
//
//     class test_cls extends base_cls;
//       int a = 2;
//       virtual function void print();
//         $display(a);
//       endfunction
//     endclass
//
//     base_cls test_obj;
//
//     initial begin
//       test_obj = new;       // line 32, 'new' at column 14
//
//       test_obj.print();
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.21 (Abstract classes and pure virtual methods): an object of an abstract
// (virtual) class shall not be constructed directly; its constructor may only run through the
// constructor chain of a non-abstract derived class. Declaring a handle of an abstract class type is legal; 'new'
// applied to it is not, since the class of the object 'test_obj = new' would create is base_cls itself.
//
// Checked:
//   - base_cls is a virtual (abstract) class whose 'print' is a pure virtual prototype; test_cls
//     extends it and is not abstract
//   - test_obj is declared with the abstract class type base_cls (legal)
//   - HLC reports an illegal construction of base_cls at the 'new' of 'test_obj = new;'
//   - 'test_obj.print();' is a method call naming the prototype base_cls::print, the method of
//     test_obj's declared class (calling it through a base handle is legal, Sec 8.20)

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>

namespace hlc {

class AbstractClassInstTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.21--abstract_class_inst.hlc"}); }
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

  static const hldb::Variable *getTestObj() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("test_obj", top->getVariables());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || (top->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    return (init == nullptr) ? nullptr : init->getStmt<hldb::Begin>();
  }
};

TEST_F(AbstractClassInstTest, BaseClsIsAbstractWithPurePrint) {
  const hldb::ClassDefn *const base = getClass("base_cls");
  ASSERT_NE(base, nullptr);
  EXPECT_TRUE(base->getVirtual()) << "base_cls is declared 'virtual class' (Sec 8.21)";
  const hldb::FunctionDecl *const proto = getBasePrototype();
  ASSERT_NE(proto, nullptr);
  EXPECT_TRUE(proto->getVirtual());
  EXPECT_TRUE(proto->getPure());
  EXPECT_EQ(proto->getTaskFunc(), nullptr) << "a pure virtual method has no body (Sec 8.21)";
}

TEST_F(AbstractClassInstTest, TestClsIsConcreteAndExtendsBaseCls) {
  const hldb::ClassDefn *const base = getClass("base_cls");
  const hldb::ClassDefn *const test = getClass("test_cls");
  ASSERT_NE(base, nullptr);
  ASSERT_NE(test, nullptr);
  EXPECT_FALSE(test->getVirtual());
  EXPECT_EQ(hldb::getBaseClass(test), base);
  const hldb::Function *const print = hldb::findByName<hldb::Function>("print", test->getMethods());
  ASSERT_NE(print, nullptr) << "test_cls implements print()";
  EXPECT_TRUE(print->getVirtual());
  EXPECT_FALSE(print->getPure());
}

TEST_F(AbstractClassInstTest, TestObjIsAbstractClassHandle) {
  const hldb::Variable *const testObj = getTestObj();
  ASSERT_NE(testObj, nullptr);
  const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(testObj);
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getClassDefn(), getClass("base_cls"))
      << "declaring a handle of an abstract class type is legal (Sec 8.21)";
}

TEST_F(AbstractClassInstTest, ConstructingAbstractClassIsReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalConstruction, "base_cls", 32, 14), nullptr)
      << "'test_obj = new;' constructs the virtual class base_cls (Sec 8.21: an abstract class shall "
         "not be constructed directly)";
}

TEST_F(AbstractClassInstTest, PrintCallNamesBasePrototype) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);
  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(call, nullptr) << "statement 1 should be the method call 'test_obj.print()'";
  EXPECT_EQ(call->getName(), std::string_view("print"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getActual(), getTestObj());
  ASSERT_NE(getBasePrototype(), nullptr);
  EXPECT_EQ(call->getTaskFuncDecl(), getBasePrototype())
      << "test_obj is a base_cls handle, so the call names the prototype base_cls::print";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
