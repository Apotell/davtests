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

// Source under test: tests/Google/generic/class/class_test_58.sv
//
//   15: typedef int data_type_or_module_type;
//   16:
//   17: class fields_with_modifiers;
//   18:   const static data_type_or_module_type foo1 = 4'hf;
//   19:   static const data_type_or_module_type foo3 = 1, foo4 = 2;
//   20: endclass
//   21:
//   22: module test;
//   23: endmodule
//
// IEEE 1800-2023:
//   - A.1.9 class_property: "const { class_item_qualifier } data_type
//     const_identifier [ = constant_expression ] ;" covers line 18 ("const"
//     first, then "static"), and "{ property_qualifier } data_declaration",
//     with "static" as the qualifier and "const" starting the
//     data_declaration (A.2.1.3), covers line 19. Both orders declare
//     static constant properties.
//   - Sec 8.19: each is a global constant: declared const with its initial
//     value in its declaration, and, as global constants typically are, it
//     is also declared static. Sec 8.9: each is declared static, so it is a
//     static class property.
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
//   - All three are constant and static, whichever order the qualifiers are
//     written in, and both names of line 19 get the qualifiers.
//   - foo1, foo3 and foo4 are initialized with 4'hf, 1 and 2 as written.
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

class ClassTest58Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_58.hlc"}); }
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

TEST_F(ClassTest58Test, ClassIsInCompilationUnit) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr) << "Sec 3.12.1: the class is declared in the compilation-unit scope";
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: no extends clause";
}

TEST_F(ClassTest58Test, ClassHasThreeProperties) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 3u);
  for (std::string_view name : kProperties) {
    EXPECT_NE(getProperty(name), nullptr) << "property '" << name << "' not found";
  }
}

TEST_F(ClassTest58Test, PropertiesAreTypedByUnitTypedefAndPublic) {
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

// "const static" (line 18) and "static const" (line 19) both declare static constants.
TEST_F(ClassTest58Test, PropertiesAreStaticConstants) {
  for (std::string_view name : kProperties) {
    SCOPED_TRACE(std::string(name));
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr);
    EXPECT_TRUE(property->getConstantVariable()) << "Sec 8.19: declared with the 'const' qualifier";
    EXPECT_FALSE(property->getAutomatic()) << "Sec 8.9: declared 'static', so it is a static class property";
  }
}

// Sec 8.19: a global constant includes its initial value in its declaration.
TEST_F(ClassTest58Test, PropertiesKeepTheirInitializers) {
  const std::pair<std::string_view, std::string_view> expected[] = {{"foo1", "4'hf"}, {"foo3", "1"}, {"foo4", "2"}};
  for (const std::pair<std::string_view, std::string_view> &entry : expected) {
    const hldb::Variable *const property = getProperty(entry.first);
    ASSERT_NE(property, nullptr) << "property '" << entry.first << "' not found";
    const hldb::Constant *const init = property->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "'" << entry.first << "' is declared with a constant initializer";
    EXPECT_EQ(init->getDecompile(), entry.second);
  }
}

TEST_F(ClassTest58Test, CompilesWithoutErrors) {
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
