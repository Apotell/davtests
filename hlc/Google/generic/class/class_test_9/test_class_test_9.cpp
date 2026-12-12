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

// Tests for tests/Google/generic/class/class_test_9.sv (tags: 6.15 8.3)
//   15: class Foo #(int N);
//   16: endclass
//   17:
//   18: module test;
//   19: endmodule
//
// IEEE 1800-2023 Sec 8.25, 6.20.1: a parameter in a parameter_port_list may be declared
// without a default value ('#(int N)'); every specialization then has to assign it a value. Foo is
// never used, so no specialization exists and the file is legal. N is an overridable value
// parameter of type int, not a localparam. Foo is declared outside any other scope, so it belongs
// to the compilation-unit scope (Sec 3.12.1).
//
// Checked:
//   - the Foo definition is in the compilation unit and is not a specialization
//   - Foo has one parameter, N: not a localparam, of type int, without a default value
//   - no specialization of Foo exists
//   - the file compiles without errors

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/parameter.h>
#include <hldb/typespec.h>
#include <hldb/unit.h>

namespace hlc {

class ClassTest9Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_9.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The Foo definition (findByDefName skips specializations).
  static const hldb::ClassDefn *getFoo() {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("Foo", m_unit->getClassDefns());
  }
};

TEST_F(ClassTest9Test, FooDefinition) {
  const hldb::ClassDefn *const foo = getFoo();
  ASSERT_NE(foo, nullptr) << "class Foo not found in the compilation unit";
  EXPECT_EQ(foo->getDefName(), std::string_view("Foo"));
  EXPECT_EQ(hldb::getCompilationUnit(foo), m_unit);
  EXPECT_FALSE(foo->getIsSpecialization());
  EXPECT_EQ(foo->getSpecializedFrom(), nullptr);
  EXPECT_FALSE(foo->getVirtual());
  EXPECT_EQ(foo->getExtends(), nullptr) << "Foo has no 'extends' clause";
}

TEST_F(ClassTest9Test, ParameterNHasNoDefault) {
  const hldb::ClassDefn *const foo = getFoo();
  ASSERT_NE(foo, nullptr);
  ASSERT_NE(foo->getParameters(), nullptr);
  EXPECT_EQ(foo->getParameters()->size(), 1u) << "Foo declares one parameter";
  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", foo->getParameters());
  ASSERT_NE(n, nullptr) << "value parameter 'N' not found";
  EXPECT_FALSE(n->getLocalParam()) << "'N' is in the class's parameter port list";
  const hldb::Typespec *const ts = hldb::getTypespec(n);
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getAnyType(), hldb::AnyType::IntTypespec) << "'N' is declared 'int'";
  EXPECT_EQ(n->getExpr(), nullptr) << "'#(int N)' gives N no default value (Sec 6.20.1)";
}

TEST_F(ClassTest9Test, NoSpecializationOfFoo) {
  ASSERT_NE(m_unit, nullptr);
  ASSERT_NE(m_unit->getClassDefns(), nullptr);
  for (const hldb::ClassDefn *const cls : *m_unit->getClassDefns()) {
    EXPECT_FALSE(cls->getIsSpecialization()) << "Foo is never used with parameter values, so it has no "
                                                "specialization (Sec 8.25)";
  }
}

TEST_F(ClassTest9Test, CompilerReportsNoErrors) {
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
