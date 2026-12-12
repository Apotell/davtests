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

// Tests for tests/Google/generic/class/class_test_7.sv (tags: 6.15 8.3)
//   15: package Package;
//   16:   class Bar; endclass
//   17: endpackage
//   18:
//   19: class Foo extends Package::Bar; endclass
//   20:
//   21: module test;
//   22: endmodule
//
// IEEE 1800-2023 Sec 8.13, 26.3: the base class in an 'extends' clause is a class_type, which may
// be qualified with a package scope (A.2.2.1, class_type ::= ps_class_identifier ...). So
// 'extends Package::Bar' names the class Bar declared in package Package, without any import.
// Bar belongs to the package; Foo is declared outside any other scope, so it belongs to the
// compilation-unit scope (Sec 3.12.1).
//
// Checked:
//   - package Package declares class Bar; Bar is not declared in the compilation unit
//   - Foo is a class definition of the compilation unit
//   - Foo extends exactly one class, the Bar of package Package
//   - Foo is listed among the classes derived from Package::Bar
//   - the file compiles without errors

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/package.h>
#include <hldb/ref_typespec.h>
#include <hldb/unit.h>

#include <algorithm>

namespace hlc {

class ClassTest7Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_7.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("Package", m_design->getAllPackages());
  }

  // Bar, declared in package Package.
  static const hldb::ClassDefn *getBar() {
    const hldb::Package *const pkg = getPackage();
    return (pkg == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("Bar", pkg->getClassDefns());
  }

  // Foo, declared in the compilation-unit scope.
  static const hldb::ClassDefn *getFoo() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("Foo", m_unit->getClassDefns());
  }
};

TEST_F(ClassTest7Test, PackageDeclaresBar) {
  ASSERT_NE(getPackage(), nullptr) << "package Package not found";
  const hldb::ClassDefn *const bar = getBar();
  ASSERT_NE(bar, nullptr) << "class Bar is declared in package Package";
  EXPECT_EQ(bar->getParent(), getPackage());
  EXPECT_FALSE(bar->getIsSpecialization());
  EXPECT_EQ(bar->getExtends(), nullptr) << "Bar has no 'extends' clause";
  ASSERT_NE(m_unit, nullptr);
  EXPECT_EQ(hldb::findByDefName<hldb::ClassDefn>("Bar", m_unit->getClassDefns()), nullptr)
      << "Bar belongs to the package, not to the compilation-unit scope";
}

TEST_F(ClassTest7Test, FooIsDeclaredInCompilationUnit) {
  const hldb::ClassDefn *const foo = getFoo();
  ASSERT_NE(foo, nullptr) << "class Foo is declared in the compilation-unit scope (Sec 3.12.1)";
  EXPECT_EQ(hldb::getCompilationUnit(foo), m_unit);
  EXPECT_FALSE(foo->getIsSpecialization());
  EXPECT_FALSE(foo->getVirtual());
}

TEST_F(ClassTest7Test, FooExtendsPackageBar) {
  const hldb::ClassDefn *const foo = getFoo();
  const hldb::ClassDefn *const bar = getBar();
  ASSERT_NE(foo, nullptr);
  ASSERT_NE(bar, nullptr);

  const hldb::Extends *const extends = foo->getExtends();
  ASSERT_NE(extends, nullptr) << "Foo has an 'extends' clause";
  const hldb::RefTypespecCollection *const types = extends->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u) << "a class extends exactly one class (Sec 8.13)";
  const hldb::ClassTypespec *const ct = hldb::getActual<hldb::ClassTypespec>(types->front());
  ASSERT_NE(ct, nullptr) << "'Package::Bar' names a class type";
  EXPECT_EQ(ct->getDefName(), std::string_view("Bar"));
  EXPECT_EQ(ct->getClassDefn(), bar) << "'Package::Bar' is the Bar declared in package Package";
  EXPECT_EQ(hldb::getBaseClass(foo), bar);
}

TEST_F(ClassTest7Test, FooIsDerivedFromPackageBar) {
  const hldb::ClassDefn *const foo = getFoo();
  const hldb::ClassDefn *const bar = getBar();
  ASSERT_NE(foo, nullptr);
  ASSERT_NE(bar, nullptr);
  ASSERT_NE(bar->getDerivedClasses(), nullptr);
  EXPECT_NE(std::find(bar->getDerivedClasses()->cbegin(), bar->getDerivedClasses()->cend(), foo),
            bar->getDerivedClasses()->cend())
      << "Foo is listed among the classes derived from Package::Bar";
}

TEST_F(ClassTest7Test, CompilerReportsNoErrors) {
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
