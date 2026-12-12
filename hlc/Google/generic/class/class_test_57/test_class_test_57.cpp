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

// Source under test: tests/Google/generic/class/class_test_57.sv
//
//   15: typedef int data_type_or_module_type;
//   16:
//   17: class fields_with_modifiers;
//   18:   const data_type_or_module_type foo1 = 4'hf;
//   19:   static data_type_or_module_type foo3, foo4;
//   20: endclass
//   21:
//   22: module test;
//   23: endmodule
//
// IEEE 1800-2023:
//   - Sec 8.19: foo1 is a global constant class property: it is declared
//     const and includes its initial value in its declaration. It is not
//     declared static, so it is still an instance property (Sec 8.9).
//   - Sec 8.9: foo3 and foo4 are declared static, so they are static class
//     properties shared by all instances; they are not constant.
//   - Sec 6.18, 3.12.1: data_type_or_module_type is a typedef of int in the
//     compilation-unit scope, where the class is declared too.
//   - Sec 8.18: no local/protected qualifier, so every property is public.
//   - Ch. 37: a const variable carries vpiConstantVariable; a static one is
//     not automatic.
//
// Checked:
//   - fields_with_modifiers is a user-defined class of the compilation unit
//     with exactly the three properties foo1, foo3, foo4.
//   - All three are typed by the compilation-unit typedef
//     data_type_or_module_type (an alias of int) and are public.
//   - foo1 is constant, an instance property, initialized with 4'hf.
//   - foo3 and foo4 are static, not constant, without initializer.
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

namespace hlc {

class ClassTest57Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_57.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static constexpr std::string_view kProperties[] = {"foo1", "foo3", "foo4"};

  static const hldb::ClassDefn *getClass() {
    return (m_unit == nullptr) ? nullptr
                               : hldb::findByDefName<hldb::ClassDefn>("fields_with_modifiers", m_unit->getClassDefns());
  }

  static const hldb::Variable *getProperty(std::string_view name) {
    const hldb::ClassDefn *const cls = getClass();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, cls->getVariables());
  }
};

TEST_F(ClassTest57Test, ClassIsInCompilationUnit) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr) << "Sec 3.12.1: the class is declared in the compilation-unit scope";
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: no extends clause";
}

TEST_F(ClassTest57Test, ClassHasThreeProperties) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 3u);
  for (std::string_view name : kProperties) {
    EXPECT_NE(getProperty(name), nullptr) << "property '" << name << "' not found";
  }
}

TEST_F(ClassTest57Test, PropertiesAreTypedByUnitTypedefAndPublic) {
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
    EXPECT_EQ(property->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier";
  }
}

// Sec 8.19: "const" with an initial value declares a global constant.
TEST_F(ClassTest57Test, Foo1IsConstantInstanceProperty) {
  const hldb::Variable *const foo1 = getProperty("foo1");
  ASSERT_NE(foo1, nullptr);
  EXPECT_TRUE(foo1->getConstantVariable()) << "Sec 8.19: 'foo1' is declared with the 'const' qualifier";
  EXPECT_TRUE(foo1->getAutomatic()) << "Sec 8.9: 'static' is not written, so 'foo1' is an instance property";
  const hldb::Constant *const init = foo1->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "Sec 8.19: a global constant includes its initial value in its declaration";
  EXPECT_EQ(init->getDecompile(), std::string_view("4'hf"));
}

// Sec 8.9: "static" applies to both names of the declaration.
TEST_F(ClassTest57Test, Foo3AndFoo4AreStaticNonConstant) {
  for (std::string_view name : {"foo3", "foo4"}) {
    SCOPED_TRACE(std::string(name));
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr);
    EXPECT_FALSE(property->getAutomatic()) << "Sec 8.9: declared 'static', so it is a static class property";
    EXPECT_FALSE(property->getConstantVariable()) << "Sec 8.19: no 'const' qualifier";
    EXPECT_EQ(property->getExpr(), nullptr) << "declared without an initializer";
  }
}

TEST_F(ClassTest57Test, CompilesWithoutErrors) {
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
