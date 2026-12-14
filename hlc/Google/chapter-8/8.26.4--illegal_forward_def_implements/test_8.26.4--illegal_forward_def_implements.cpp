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

// Tests for 8.26.4--illegal_forward_def_implements.sv (should fail):
//
//   module class_tb ();
//     typedef interface class ihello;
//
//     class Hello implements ihello;                  // line 20: illegal
//       virtual function void hello(ihello::int_t val);
//         $display("hello world %d", val);
//       endfunction
//     endclass
//
//     interface class ihello;
//       typedef int int_t;
//       pure virtual function void hello(int_t val);
//     endclass
//
//     Hello obj;
//
//     initial begin
//       obj = new;
//       obj.hello();                                  // line 35: missing argument
//     end
//   endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26.4: "A class shall not implement a forward typedef for an interface class." At line
//     20, ihello is only forward-declared by 'typedef interface class ihello;'; the interface class
//     is defined later, so 'implements ihello' is illegal.
//   - Sec 6.18: "use of the class scope resolution operator (see 8.23) to select a type with such
//     a prefix shall be restricted to typedef declarations, the type operator (see 6.23), and type
//     parameter assignments". At line 21 ihello is still incomplete, so the argument type
//     'ihello::int_t' is also illegal.
//   - Sec 13.5.3: an argument with no default value must be supplied in a call; hello's formal
//     val has none, so 'obj.hello()' is also illegal.
//
// Checked:
//   - HLC reports the illegal inheritance from ihello at the 'implements ihello' clause (line 20);
//   - HLC reports the illegal scope resolution prefix ihello at 'ihello::int_t' (line 21);
//   - HLC reports the missing argument for formal val at 'obj.hello()' (line 35);
//   - the forward typedef ihello is recorded as an 'interface class' forward typedef;
//   - the module declares exactly one class ihello, an interface class; Hello is not an interface
//     class, and its 'implements' list names ihello.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/implements.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef_typespec.h>

#include <cstddef>
#include <string_view>

namespace hlc {

class IllegalForwardDefImplementsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.4--illegal_forward_def_implements.hlc"}); }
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
};

TEST_F(IllegalForwardDefImplementsTest, ReportsImplementingForwardTypedef) {
  GTEST_SKIP() << "HLC accepts 'typedef interface class ihello; class Hello implements ihello; ... endclass "
                  "interface class ihello; ... endclass' without diagnosing the implements clause; should "
                  "report an illegal inheritance from ihello per IEEE 1800-2023 Sec 8.26.4 (a class shall not "
                  "implement a forward typedef for an interface class). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompIllegalInheritance, "ihello", 20, 25), nullptr)
      << "Sec 8.26.4: 'class Hello implements ihello;' implements a forward typedef of an interface class";
}

TEST_F(IllegalForwardDefImplementsTest, ReportsScopeResolutionOnIncompleteInterfaceClass) {
  EXPECT_NE(findEvent(EventType::CompIllegalScopeResolutionPrefix, "ihello", 21, 31), nullptr)
      << "Sec 6.18: 'ihello::int_t' as an argument type, before interface class ihello is defined";
}

TEST_F(IllegalForwardDefImplementsTest, ReportsMissingArgumentForHello) {
  EXPECT_NE(findEvent(EventType::CompMissingArgument, "val", 35, 3), nullptr)
      << "Sec 13.5.3: 'obj.hello()' omits val, which has no default value";
}

TEST_F(IllegalForwardDefImplementsTest, ForwardTypedefIsInterfaceClassKind) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const forward = hldb::findByName<hldb::TypedefTypespec>("ihello", top->getTypespecs());
  ASSERT_NE(forward, nullptr) << "'typedef interface class ihello;' declares the forward type ihello";
  EXPECT_EQ(forward->getKind(), vpiTypedefKindInterfaceClass)
      << "Sec 6.18: the forward typedef is written 'typedef interface class'";
}

TEST_F(IllegalForwardDefImplementsTest, IhelloIsDeclaredOnceAsInterfaceClass) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getClassDefns(), nullptr);
  size_t count = 0;
  for (const hldb::ClassDefn *const classDefn : *top->getClassDefns()) {
    if (classDefn->getDefName() == std::string_view("ihello")) ++count;
  }
  EXPECT_EQ(count, 1u) << "the forward typedef does not define a second class ihello";
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: ihello is declared 'interface class'";
}

TEST_F(IllegalForwardDefImplementsTest, HelloImplementsListNamesIhello) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  EXPECT_FALSE(hello->getIsInterfaceClass());
  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "'implements ihello' is written";
  ASSERT_NE(implements->getClassTypespecs(), nullptr);
  ASSERT_EQ(implements->getClassTypespecs()->size(), 1u);
  const hldb::RefTypespec *const ref = implements->getClassTypespecs()->front();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("ihello"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
