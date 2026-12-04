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

// Tests for 8.26.5--invalid_interface_instantiation.sv (should fail):
//
//   module class_tb ();
//     interface class ihello;
//       pure virtual function void hello();
//     endclass
//
//     ihello obj;
//
//     initial begin
//       obj = new;          // line 25: illegal
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.26.5: a variable of an interface class type can be declared, but an
// interface class cannot be constructed: 'new' on an interface class handle is illegal.
//
// Checked:
//   - HLC reports the illegal construction of ihello at 'new' (line 25);
//   - ihello is an interface class with the pure virtual method hello;
//   - the module variable obj, a legal declaration, is typed by ihello.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/task_func.h>
#include <hldb/task_func_decl.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class InvalidInterfaceInstantiationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.5--invalid_interface_instantiation.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getIhello() {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>("ihello", top->getClassDefns());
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
};

TEST_F(InvalidInterfaceInstantiationTest, ReportsConstructionOfInterfaceClass) {
  EXPECT_NE(findEvent(EventType::CompIllegalConstruction, "ihello", 25, 9), nullptr)
      << "Sec 8.26.5: 'obj = new;' constructs the interface class ihello";
}

TEST_F(InvalidInterfaceInstantiationTest, IhelloIsInterfaceClassWithPureVirtualHello) {
  const hldb::ClassDefn *const ihello = getIhello();
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: ihello is declared 'interface class'";
  EXPECT_TRUE(isPureVirtualMethod(hldb::getDeclaredMethod(ihello, "hello")))
      << "Sec 8.26: 'pure virtual function void hello();' is a pure virtual method of ihello";
}

TEST_F(InvalidInterfaceInstantiationTest, VariableObjIsTypedIhello) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const obj = hldb::findByName<hldb::Variable>("obj", top->getVariables());
  ASSERT_NE(obj, nullptr);
  const hldb::ClassTypespec *const ct = hldb::getTypedefTarget<hldb::ClassTypespec>(obj);
  ASSERT_NE(ct, nullptr) << "'ihello obj;' declares a class handle";
  const hldb::ClassDefn *const ihello = getIhello();
  ASSERT_NE(ihello, nullptr);
  EXPECT_EQ(ct->getClassDefn(), ihello) << "Sec 8.26.5: declaring an interface class handle is legal";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
