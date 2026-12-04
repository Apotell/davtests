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

// Tests for 8.26.4--illegal_implements_parameter.sv (should fail):
//
//   module class_tb ();
//     interface class ihello;
//       typedef int int_t;
//       pure virtual function void hello(int_t val);
//     endclass
//
//     class Hello #(type T = ihello) implements T;    // line 23: illegal
//       virtual function void hello(ihello::int_t val);
//         $display("hello world %d", val);
//       endfunction
//     endclass
//
//     Hello obj;
//
//     initial begin
//       obj = new;
//       obj.hello();                                  // line 33: missing argument
//     end
//   endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26.4: "A class shall not implement a type parameter ... even if the type parameter
//     resolves to an interface class." 'implements T' is illegal although T defaults to ihello.
//   - Sec 13.5.3: an argument with no default value must be supplied in a call; hello's formal
//     val has none, so 'obj.hello()' is also illegal.
//
// Checked:
//   - HLC reports the illegal inheritance from T at the 'implements T' clause (line 23);
//   - HLC reports the missing argument for formal val at 'obj.hello()' (line 33);
//   - ihello is an interface class; Hello is not;
//   - Hello's 'implements' list names T, bound to Hello's own type parameter T.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/implements.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>

#include <string_view>

namespace hlc {

class IllegalImplementsParameterTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.4--illegal_implements_parameter.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }
};

TEST_F(IllegalImplementsParameterTest, ReportsImplementingTypeParameter) {
  EXPECT_NE(findEvent(EventType::CompIllegalInheritance, "T", 23, 44), nullptr)
      << "Sec 8.26.4: 'class Hello #(type T = ihello) implements T;' implements a type parameter";
}

TEST_F(IllegalImplementsParameterTest, ReportsMissingArgumentForHello) {
  EXPECT_NE(findEvent(EventType::CompMissingArgument, "val", 33, 3), nullptr)
      << "Sec 13.5.3: 'obj.hello()' omits val, which has no default value";
}

TEST_F(IllegalImplementsParameterTest, IhelloIsInterfaceClass) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: ihello is declared 'interface class'";
}

TEST_F(IllegalImplementsParameterTest, HelloImplementsListNamesTypeParameterT) {
  const hldb::ClassDefn *const hello = getClass("Hello");
  ASSERT_NE(hello, nullptr);
  EXPECT_FALSE(hello->getIsInterfaceClass());

  const hldb::TypeParameter *const t = hldb::findByName<hldb::TypeParameter>("T", hello->getParameters());
  ASSERT_NE(t, nullptr) << "Sec 8.25: '#(type T = ihello)' declares the type parameter T";

  const hldb::Implements *const implements = hello->getImplements();
  ASSERT_NE(implements, nullptr) << "'implements T' is written";
  ASSERT_NE(implements->getClassTypespecs(), nullptr);
  ASSERT_EQ(implements->getClassTypespecs()->size(), 1u);
  const hldb::RefTypespec *const ref = implements->getClassTypespecs()->front();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("T"));
  EXPECT_EQ(ref->getActual(), t) << "within Hello, the name T is its own type parameter";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
