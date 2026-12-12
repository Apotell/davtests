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

// Source under test: tests/Google/generic/class/class_test_56.sv
//
//   15: typedef int data_type_or_module_type;
//   16:
//   17: class Driver;
//   18:   data_type_or_module_type foo1;
//   19:   data_type_or_module_type foo2 = 1'b1;
//   20:   data_type_or_module_type foo3, foo4;
//   21:   data_type_or_module_type foo5 = 5, foo6 = 6;
//   22: endclass
//   23:
//   24: module test;
//   25: endmodule
//
// IEEE 1800-2023:
//   - Sec 6.18: data_type_or_module_type is a typedef of int declared in the
//     compilation-unit scope (Sec 3.12.1), where the class Driver is declared
//     too.
//   - Sec 8.3, A.1.9, A.2.1.3: each class property is a data_declaration whose
//     list_of_variable_decl_assignments can declare several variables, each
//     with its own optional initializer; all names of one declaration share
//     its data type.
//   - Sec 8.9, 8.18, 8.19: no qualifier is written, so every property is a
//     public, non-constant instance property.
//
// Checked:
//   - Driver is a user-defined class of the compilation unit with exactly the
//     six properties foo1..foo6.
//   - Each property's type is the compilation-unit typedef
//     data_type_or_module_type, an alias of int.
//   - foo1, foo3 and foo4 have no initializer; foo2, foo5 and foo6 are
//     initialized with 1'b1, 5 and 6 as written.
//   - Each property is a public, non-constant instance property.
//   - The file is legal: it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string>
#include <string_view>
#include <utility>

namespace hlc {

class ClassTest56Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_56.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static constexpr std::string_view kProperties[] = {"foo1", "foo2", "foo3", "foo4", "foo5", "foo6"};

  static const hldb::ClassDefn *getDriver() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("Driver", m_unit->getClassDefns());
  }

  static const hldb::Variable *getProperty(std::string_view name) {
    const hldb::ClassDefn *const driver = getDriver();
    return (driver == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, driver->getVariables());
  }
};

TEST_F(ClassTest56Test, DriverIsInCompilationUnit) {
  const hldb::ClassDefn *const driver = getDriver();
  ASSERT_NE(driver, nullptr) << "Sec 3.12.1: the class is declared in the compilation-unit scope";
  EXPECT_EQ(driver->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(driver->getExtends(), nullptr) << "Sec 8.13: no extends clause";
}

// Lines 20-21 declare two properties each.
TEST_F(ClassTest56Test, DriverHasSixProperties) {
  const hldb::ClassDefn *const driver = getDriver();
  ASSERT_NE(driver, nullptr);
  ASSERT_NE(driver->getVariables(), nullptr);
  EXPECT_EQ(driver->getVariables()->size(), 6u);
  for (std::string_view name : kProperties) {
    EXPECT_NE(getProperty(name), nullptr) << "property '" << name << "' not found";
  }
}

TEST_F(ClassTest56Test, PropertiesAreTypedByUnitTypedef) {
  ASSERT_NE(m_unit, nullptr);
  const hldb::Typedef *const expected =
      hldb::findByName<hldb::Typedef>("data_type_or_module_type", m_unit->getTypedefs());
  ASSERT_NE(expected, nullptr) << "Sec 3.12.1: the typedef is declared in the compilation unit";
  for (std::string_view name : kProperties) {
    SCOPED_TRACE(std::string(name));
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr);
    const hldb::TypedefTypespec *const type = hldb::getTypespec<hldb::TypedefTypespec>(property);
    ASSERT_NE(type, nullptr) << "the property is declared with the typedef's name";
    EXPECT_EQ(type->getTypedef(), expected);
    const hldb::Typespec *const target = hldb::getTypedefTarget(property);
    ASSERT_NE(target, nullptr);
    EXPECT_EQ(target->getAnyType(), hldb::AnyType::IntTypespec) << "Sec 6.18: the typedef is an alias of int";
  }
}

TEST_F(ClassTest56Test, PropertiesWithoutInitializer) {
  for (std::string_view name : {"foo1", "foo3", "foo4"}) {
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr) << "property '" << name << "' not found";
    EXPECT_EQ(property->getExpr(), nullptr) << "'" << name << "' is declared without an initializer";
  }
}

// Each name of "foo5 = 5, foo6 = 6" keeps its own initializer.
TEST_F(ClassTest56Test, PropertiesWithInitializer) {
  const std::pair<std::string_view, std::string_view> expected[] = {{"foo2", "1'b1"}, {"foo5", "5"}, {"foo6", "6"}};
  for (const std::pair<std::string_view, std::string_view> &entry : expected) {
    const hldb::Variable *const property = getProperty(entry.first);
    ASSERT_NE(property, nullptr) << "property '" << entry.first << "' not found";
    const hldb::Constant *const init = property->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "'" << entry.first << "' is declared with a constant initializer";
    EXPECT_EQ(init->getDecompile(), entry.second);
  }
}

TEST_F(ClassTest56Test, PropertiesArePublicNonConstantInstanceProperties) {
  for (std::string_view name : kProperties) {
    SCOPED_TRACE(std::string(name));
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr);
    EXPECT_EQ(property->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier";
    EXPECT_TRUE(property->getAutomatic()) << "Sec 8.9: 'static' is not written, so this is an instance property";
    EXPECT_FALSE(property->getConstantVariable()) << "Sec 8.19: no 'const' qualifier";
  }
}

TEST_F(ClassTest56Test, CompilesWithoutErrors) {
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
