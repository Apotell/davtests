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

// Tests for tests/Google/generic/class/class_test_6.sv (tags: 6.15 8.3)
//   15: class Bar; endclass
//   16: class Foo extends Bar; endclass
//   17:
//   18: module test;
//   19: endmodule
//
// IEEE 1800-2023 Sec 8.3, 8.13: 'class Foo extends Bar' declares Foo as a subclass of Bar, so Bar
// is the base class of Foo and Foo is among the classes derived from Bar (Sec 37.31, vpiExtends,
// vpiDerivedClasses). Both classes are declared outside any other scope, so they belong to the
// compilation-unit scope (Sec 3.12.1), not to module test.
//
// Checked:
//   - Bar and Foo are class definitions of the compilation unit, not specializations, not virtual
//   - Bar extends nothing; Foo extends exactly one class, Bar
//   - Foo is listed among the classes derived from Bar
//   - module test declares no class
//   - the file compiles without errors

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/unit.h>

#include <algorithm>

namespace hlc {

class ClassTest6Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_6.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // A class declared in the compilation-unit scope.
  static const hldb::ClassDefn *getClass(std::string_view defName) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(defName, m_unit->getClassDefns());
  }

  // Checks `cls` is a plain class definition of the compilation unit.
  static void checkDefinition(const hldb::ClassDefn *cls) {
    ASSERT_NE(cls, nullptr);
    EXPECT_EQ(hldb::getCompilationUnit(cls), m_unit) << cls->getDefName() << " is in the compilation-unit scope";
    EXPECT_FALSE(cls->getIsSpecialization());
    EXPECT_EQ(cls->getSpecializedFrom(), nullptr);
    EXPECT_FALSE(cls->getVirtual()) << cls->getDefName() << " is declared without 'virtual'";
    EXPECT_TRUE((cls->getParameters() == nullptr) || cls->getParameters()->empty())
        << cls->getDefName() << " has no parameters";
  }
};

TEST_F(ClassTest6Test, BarDefinition) {
  const hldb::ClassDefn *const bar = getClass("Bar");
  ASSERT_NE(bar, nullptr) << "class Bar not found in the compilation unit";
  checkDefinition(bar);
  EXPECT_EQ(bar->getExtends(), nullptr) << "Bar has no 'extends' clause";
}

TEST_F(ClassTest6Test, FooDefinition) {
  const hldb::ClassDefn *const foo = getClass("Foo");
  ASSERT_NE(foo, nullptr) << "class Foo not found in the compilation unit";
  checkDefinition(foo);
}

TEST_F(ClassTest6Test, FooExtendsBar) {
  const hldb::ClassDefn *const foo = getClass("Foo");
  const hldb::ClassDefn *const bar = getClass("Bar");
  ASSERT_NE(foo, nullptr);
  ASSERT_NE(bar, nullptr);

  const hldb::Extends *const extends = foo->getExtends();
  ASSERT_NE(extends, nullptr) << "Foo has an 'extends' clause";
  const hldb::RefTypespecCollection *const types = extends->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u) << "a class extends exactly one class (Sec 8.13)";
  const hldb::ClassTypespec *const ct = hldb::getActual<hldb::ClassTypespec>(types->front());
  ASSERT_NE(ct, nullptr) << "the 'extends' clause names a class type";
  EXPECT_EQ(ct->getDefName(), std::string_view("Bar"));
  EXPECT_EQ(ct->getClassDefn(), bar);
  EXPECT_EQ(hldb::getBaseClass(foo), bar);
}

TEST_F(ClassTest6Test, FooIsDerivedFromBar) {
  const hldb::ClassDefn *const foo = getClass("Foo");
  const hldb::ClassDefn *const bar = getClass("Bar");
  ASSERT_NE(foo, nullptr);
  ASSERT_NE(bar, nullptr);
  ASSERT_NE(bar->getDerivedClasses(), nullptr);
  EXPECT_NE(std::find(bar->getDerivedClasses()->cbegin(), bar->getDerivedClasses()->cend(), foo),
            bar->getDerivedClasses()->cend())
      << "Foo is listed among the classes derived from Bar";
  EXPECT_TRUE((foo->getDerivedClasses() == nullptr) || foo->getDerivedClasses()->empty()) << "no class extends Foo";
}

TEST_F(ClassTest6Test, ModuleTestDeclaresNoClass) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  EXPECT_TRUE((test->getClassDefns() == nullptr) || test->getClassDefns()->empty())
      << "Bar and Foo are declared outside module test (Sec 3.12.1)";
}

TEST_F(ClassTest6Test, CompilerReportsNoErrors) {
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
