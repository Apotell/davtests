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

// Validates the HLDB graph for a module with an anonymous enum:
//   module top();
//     enum {a, b, c} val;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.19 "Enumerations", p.119):
//   "enum {red, yellow, green} light1, light2; // anonymous int type" --
//   an enum with no explicit base type defaults to int, and members
//   auto-increment from 0. "enum {a, b, c} val;" is exactly this legal,
//   anonymous, auto-incrementing form. No :should_fail_because: tag.
//   Also (6.8): "enum" is a data_type alternative, never net_type --
//   "val" must be a Variable, not a Net (fixed from a prior Net-based
//   version, the same misclassification bug found elsewhere this
//   session).
//
// Checked:
//   - design has module top
//   - module has 1 typespec: anonymous EnumTypespec (no TypedefTypespec wrapper)
//   - anonymous EnumTypespec has 3 consts: a, b, c
//   - top has no processes
//   - variable "val" exists
//   - variable "val" RefTypespec vpiActual resolves directly to EnumTypespec
//     (not through a TypedefTypespec)
//   - variable "val" has no initial value
//   - anonymous EnumTypespec's base typespec is the default signed int
//     ("In the absence of a data type declaration, the default data type
//     shall be int.")
//   - enum consts a, b, c have no stored implicit default value (HLC does not
//     materialize the implicit values 0, 1, 2)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>

#include <cstdint>
#include <optional>
#include <string_view>

namespace hlc {

class EnumAnonTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.19--enum_anon.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EnumAnonTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

// ---------------------------------------------------------------------------
// Module has 1 typespec: anonymous EnumTypespec (no TypedefTypespec wrapper)
// ---------------------------------------------------------------------------
TEST_F(EnumAnonTest, ModuleHasOneTypespec) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTypespecs(), nullptr);
  EXPECT_EQ(top->getTypespecs()->size(), 1u);
}

TEST_F(EnumAnonTest, TypespecIsAnonymousEnum) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *const enumTs = any_cast<hldb::EnumTypespec>(top->getTypespecs()->at(0));
  ASSERT_NE(enumTs, nullptr) << "anonymous enum has EnumTypespec directly, no TypedefTypespec";
}

TEST_F(EnumAnonTest, EnumHasThreeConsts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *const enumTs = any_cast<hldb::EnumTypespec>(top->getTypespecs()->at(0));
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  EXPECT_EQ(e->getEnumConsts()->size(), 3u);
  EXPECT_EQ(e->getEnumConsts()->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(e->getEnumConsts()->at(1)->getName(), std::string_view("b"));
  EXPECT_EQ(e->getEnumConsts()->at(2)->getName(), std::string_view("c"));
}

// ---------------------------------------------------------------------------
// No processes (no initial/always block)
// ---------------------------------------------------------------------------
TEST_F(EnumAnonTest, NoProcesses) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

// ---------------------------------------------------------------------------
// Module-level Variable "val" -> EnumTypespec directly (not via TypedefTypespec)
// ---------------------------------------------------------------------------
TEST_F(EnumAnonTest, VariableValExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const val = hldb::findByName<hldb::Variable>("val", top->getVariables());
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getName(), std::string_view("val"));
}

TEST_F(EnumAnonTest, VariableValTypespecIsEnumDirectly) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const val = hldb::findByName<hldb::Variable>("val", top->getVariables());
  ASSERT_NE(val, nullptr);
  const hldb::RefTypespec *const rts = val->getTypespec();
  ASSERT_NE(rts, nullptr);
  EXPECT_NE(rts->getActual<hldb::EnumTypespec>(), nullptr)
      << "anonymous enum: variable's typespec resolves to EnumTypespec directly";
}

TEST_F(EnumAnonTest, VariableValHasNoInitialValue) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const val = hldb::findByName<hldb::Variable>("val", top->getVariables());
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getExpr(), nullptr);
}

// ---------------------------------------------------------------------------
// Anonymous EnumTypespec's base typespec is the default int (6.19)
// ---------------------------------------------------------------------------
TEST_F(EnumAnonTest, EnumBaseTypespecDefaultsToInt) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *const enumTs = any_cast<hldb::EnumTypespec>(top->getTypespecs()->at(0));
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getBaseTypespec(), nullptr)
      << "6.19: 'In the absence of a data type declaration, the default data type shall be int.'";
  const hldb::IntTypespec *const base = e->getBaseTypespec()->getActual<hldb::IntTypespec>();
  ASSERT_NE(base, nullptr) << "enum {a, b, c} has the base type int";
  EXPECT_TRUE(base->getSigned()) << "int is a signed type (6.11)";
}

// ---------------------------------------------------------------------------
// Enum consts a, b, c have no stored implicit default value (0, 1, 2)
// ---------------------------------------------------------------------------
TEST_F(EnumAnonTest, EnumConstsHaveNoImplicitDefaultValue) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *const enumTs = any_cast<hldb::EnumTypespec>(top->getTypespecs()->at(0));
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const auto *consts = e->getEnumConsts();
  ASSERT_NE(consts, nullptr);
  ASSERT_EQ(consts->size(), 3u);
  EXPECT_EQ(consts->at(0)->getValue(), nullptr) << "'a' implicit default value 0 is not stored";
  EXPECT_EQ(consts->at(1)->getValue(), nullptr) << "'b' implicit default value 1 is not stored";
  EXPECT_EQ(consts->at(2)->getValue(), nullptr) << "'c' implicit default value 2 is not stored";
}

TEST_F(EnumAnonTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// The base typespec of the enum type of variable `name` in module enum_bases, typedefs followed.
static const hldb::Enum *enumOf(const hldb::Design *d, std::string_view name) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("enum_bases", d->getAllModules());
  if (m == nullptr) return nullptr;
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, m->getVariables());
  if (v == nullptr) return nullptr;
  const hldb::EnumTypespec *const et = hldb::getTypespec<hldb::EnumTypespec>(v);
  return (et != nullptr) ? et->getEnum() : nullptr;
}

static const hldb::Typespec *baseOf(const hldb::Design *d, std::string_view name) {
  const hldb::Enum *const e = enumOf(d, name);
  return (e != nullptr) ? hldb::getTypedefTarget(e->getBaseTypespec()) : nullptr;
}

// 6.19: an integer vector type with a packed dimension, or a signed integer atom type, as the base.
TEST_F(EnumAnonTest, IntegerTypesAsBaseType) {
  const hldb::Typespec *const logicBase = baseOf(m_design, "e_logic");
  ASSERT_NE(logicBase, nullptr);
  EXPECT_EQ(logicBase->getAnyType(), hldb::AnyType::LogicTypespec);
  EXPECT_EQ(hldb::getBitWidth(logicBase), std::optional<uint64_t>(2));

  const hldb::Typespec *const byteBase = baseOf(m_design, "e_byte");
  ASSERT_NE(byteBase, nullptr);
  EXPECT_EQ(byteBase->getAnyType(), hldb::AnyType::ByteTypespec);
  EXPECT_TRUE(hldb::getSigned(byteBase));
}

// 6.19, footnote 19: a type name denoting an integer vector or an integer atom type as the base.
TEST_F(EnumAnonTest, TypeNamesAsBaseType) {
  const hldb::Typespec *const t3Base = baseOf(m_design, "e_t3");
  ASSERT_NE(t3Base, nullptr);
  EXPECT_EQ(t3Base->getAnyType(), hldb::AnyType::BitTypespec);
  EXPECT_EQ(hldb::getBitWidth(t3Base), std::optional<uint64_t>(3));

  const hldb::Typespec *const tiBase = baseOf(m_design, "e_ti");
  ASSERT_NE(tiBase, nullptr);
  EXPECT_EQ(tiBase->getAnyType(), hldb::AnyType::IntTypespec);

  // An integer vector type name may take a packed dimension: two 3-bit elements.
  const hldb::Enum *const dimEnum = enumOf(m_design, "e_t3_dim");
  ASSERT_NE(dimEnum, nullptr);
  ASSERT_NE(dimEnum->getBaseTypespec(), nullptr);
  EXPECT_EQ(hldb::getBitWidth(dimEnum->getBaseTypespec()->getActual()), std::optional<uint64_t>(6));
}

// 6.19, Syntax 6-5: a packed dimension after the braces makes a packed array of the enum type.
TEST_F(EnumAnonTest, PackedDimensionAfterTheBraces) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("enum_bases", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("e_packed", m->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(v);
  ASSERT_NE(array, nullptr) << "e_packed is a packed array of the enum type";
  EXPECT_TRUE(array->getPacked());
  ASSERT_NE(array->getElemTypespec(), nullptr);
  const hldb::EnumTypespec *const et = array->getElemTypespec()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(et, nullptr);
  ASSERT_NE(et->getEnum(), nullptr);
  EXPECT_NE(hldb::findByName<hldb::EnumConst>("P1", et->getEnum()->getEnumConsts()), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
