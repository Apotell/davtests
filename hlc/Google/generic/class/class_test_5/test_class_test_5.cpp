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

// Tests for tests/Google/generic/class/class_test_5.sv (tags: 6.15 8.3)
//   6: virtual class automatic Foo; endclass
//
// IEEE 1800-2023 Sec 8.3, A.1.2: the class declaration is
//     class_declaration ::= [ virtual ] class [ final_specifier ] class_identifier
//         [ parameter_port_list ] [ extends ... ] [ implements ... ] ; { class_item } endclass ...
// There is no lifetime between 'class' and the class identifier (it was dropped from the grammar
// in this revision of the standard), so 'automatic' at line 6, column 15 is illegal and shall be
// reported. 'virtual' makes Foo an abstract class (Sec 8.21). Foo is declared outside any other
// scope, so it belongs to the compilation-unit scope (Sec 3.12.1).
//
// Checked:
//   - the illegal lifetime on Foo is reported at line 6, column 15
//   - Foo is still declared, in the compilation unit, as a non-parameterized class definition
//   - Foo is virtual (abstract), extends nothing and has no parameters

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/unit.h>

namespace hlc {

class ClassTest5Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_5.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Foo, declared in the compilation-unit scope.
  static const hldb::ClassDefn *getFoo() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("Foo", m_unit->getClassDefns());
  }
};

TEST_F(ClassTest5Test, ReportsIllegalLifetime) {
  EXPECT_NE(findEvent(EventType::CompIllegalClassLifetime, "Foo", 6, 15), nullptr)
      << "a class_declaration has no lifetime (IEEE 1800-2023 Sec 8.3, A.1.2): 'automatic' is illegal";
}

TEST_F(ClassTest5Test, FooIsDeclaredInCompilationUnit) {
  const hldb::ClassDefn *const foo = getFoo();
  ASSERT_NE(foo, nullptr) << "class Foo is declared in the compilation-unit scope (Sec 3.12.1)";
  EXPECT_EQ(foo->getDefName(), std::string_view("Foo"));
  EXPECT_EQ(hldb::getCompilationUnit(foo), m_unit);
  EXPECT_FALSE(foo->getIsSpecialization());
  EXPECT_EQ(foo->getSpecializedFrom(), nullptr);
}

TEST_F(ClassTest5Test, FooIsVirtual) {
  const hldb::ClassDefn *const foo = getFoo();
  ASSERT_NE(foo, nullptr);
  EXPECT_TRUE(foo->getVirtual()) << "'virtual class' declares an abstract class (Sec 8.21)";
  EXPECT_EQ(foo->getExtends(), nullptr) << "Foo has no 'extends' clause";
  EXPECT_EQ(hldb::getBaseClass(foo), nullptr);
  EXPECT_TRUE((foo->getParameters() == nullptr) || foo->getParameters()->empty()) << "Foo has no parameters";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
