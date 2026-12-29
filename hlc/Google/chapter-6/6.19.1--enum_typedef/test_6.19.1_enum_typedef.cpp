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

// Validates the HLDB graph for a module using a typedef enum:
//   module top();
//     typedef enum {a, b, c} e;
//     e val;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.19.1 "Defining new data types
// as enumerated types", p.121): "A type name can be given so that the
// same type can be used in many places. typedef enum {NO, YES}
// boolean; boolean myvar;" -- "typedef enum {a,b,c} e; e val;" is
// exactly this legal pattern. No :should_fail_because: tag.
//   Also (6.8): "val" declared with a user-defined type_identifier "e"
//   is still a variable declaration, never a net -- must be Variable,
//   not Net (fixed from a prior Net-based version).
//
// Checked:
//   - design has module top with 1 variable ('val')
//   - variable 'val' RefTypespec name is "e"
//   - variable 'val' RefTypespec vpiActual resolves to the TypedefTypespec 'e' (Sec 6.18)
//   - module owns a TypedefTypespec named "e"
//   - TypedefTypespec 'e' alias RefTypespec vpiActual resolves to EnumTypespec
//   - EnumTypespec has 3 consts: a, b, c
//   - variable 'val' has no initial value
//   - enum consts a, b, c have no stored implicit default value (HLC does not
//     materialize the implicit values 0, 1, 2)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/scope.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>

namespace hlc {

class EnumTypedefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.19.1--enum_typedef.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EnumTypedefTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

TEST_F(EnumTypedefTest, OneVariableExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 1u);
}

// ---------------------------------------------------------------------------
// Variable 'val' -- typespec RefTypespec named "e" resolves to the typedef "e"
// ---------------------------------------------------------------------------
TEST_F(EnumTypedefTest, ValVariableTypespecNameIsE) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const val = hldb::findByName<hldb::Variable>("val", top->getVariables());
  ASSERT_NE(val, nullptr);
  const hldb::RefTypespec *const rts = val->getTypespec();
  ASSERT_NE(rts, nullptr);
  EXPECT_EQ(rts->getName(), std::string_view("e"));
}

TEST_F(EnumTypedefTest, ValVariableTypespecActualIsTypedefE) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const val = hldb::findByName<hldb::Variable>("val", top->getVariables());
  ASSERT_NE(val, nullptr);
  ASSERT_NE(val->getTypespec(), nullptr);
  const hldb::Any *const actual = val->getTypespec()->getActual();
  ASSERT_NE(actual, nullptr);
  ASSERT_EQ(actual->getAnyType(), hldb::AnyType::TypedefTypespec);
  EXPECT_EQ(static_cast<const hldb::TypedefTypespec *>(actual)->getName(), std::string_view("e"));
}

// ---------------------------------------------------------------------------
// Module typespec -- TypedefTypespec named "e" whose alias -> EnumTypespec
// ---------------------------------------------------------------------------
TEST_F(EnumTypedefTest, ModuleHasTypedefTypespecE) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const td = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(td, nullptr) << "module should own a TypedefTypespec named 'e'";
  EXPECT_EQ(td->getName(), std::string_view("e"));
}

TEST_F(EnumTypedefTest, TypedefEAliasIsEnumTypespec) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const tt = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(tt, nullptr);
  const hldb::Typedef *const td = tt->getTypedef();
  ASSERT_NE(td, nullptr);
  const hldb::RefTypespec *const alias = td->getAlias();
  ASSERT_NE(alias, nullptr);
  EXPECT_NE(alias->getActual<hldb::EnumTypespec>(), nullptr) << "typedef 'e' alias should point to the EnumTypespec";
}

// ---------------------------------------------------------------------------
// EnumTypespec -- 3 constants: a, b, c
// ---------------------------------------------------------------------------
TEST_F(EnumTypedefTest, EnumHasThreeConsts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const tt = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(tt, nullptr);
  const hldb::Typedef *const td = tt->getTypedef();
  ASSERT_NE(td, nullptr);
  const hldb::EnumTypespec *const enumTs = td->getAlias()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  EXPECT_EQ(e->getEnumConsts()->size(), 3u);
}

TEST_F(EnumTypedefTest, EnumConstsAreABC) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const tt = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(tt, nullptr);
  const hldb::Typedef *const td = tt->getTypedef();
  ASSERT_NE(td, nullptr);
  const hldb::EnumTypespec *const enumTs = td->getAlias()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const auto *consts = e->getEnumConsts();
  ASSERT_NE(consts, nullptr);
  ASSERT_EQ(consts->size(), 3u);
  EXPECT_EQ(consts->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(consts->at(1)->getName(), std::string_view("b"));
  EXPECT_EQ(consts->at(2)->getName(), std::string_view("c"));
}

TEST_F(EnumTypedefTest, ValVariableHasNoInitialValue) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const val = hldb::findByName<hldb::Variable>("val", top->getVariables());
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getExpr(), nullptr);
}

// ---------------------------------------------------------------------------
// Enum consts a, b, c have no stored implicit default value (0, 1, 2)
// ---------------------------------------------------------------------------
TEST_F(EnumTypedefTest, EnumConstsHaveNoImplicitDefaultValue) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const tt = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(tt, nullptr);
  const hldb::Typedef *const td = tt->getTypedef();
  ASSERT_NE(td, nullptr);
  const hldb::EnumTypespec *const enumTs = td->getAlias()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const auto *consts = e->getEnumConsts();
  ASSERT_NE(consts, nullptr);
  ASSERT_EQ(consts->size(), 3u);
  EXPECT_EQ(consts->at(0)->getValue<hldb::Constant>(), nullptr) << "'a' implicit default value 0 is not stored";
  EXPECT_EQ(consts->at(1)->getValue<hldb::Constant>(), nullptr) << "'b' implicit default value 1 is not stored";
  EXPECT_EQ(consts->at(2)->getValue<hldb::Constant>(), nullptr) << "'c' implicit default value 2 is not stored";
}

TEST_F(EnumTypedefTest, CompilerReportsZeroErrors) {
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
