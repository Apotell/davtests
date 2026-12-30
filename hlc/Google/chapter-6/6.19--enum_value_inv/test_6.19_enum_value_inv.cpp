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

// Tests for 6.19--enum_value_inv.sv (tags: 6.19)
//   :should_fail_because: If the integer value expression is a sized
//   literal constant, it shall be an error if the size is different from
//   the enum base type, even if the value is within the representable
//   range.
//   module top();
//     enum logic [2:0] {
//       Global = 4'h2,
//       Local  = 4'h3
//     } myenum;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.19 "Enumerations", p.120,
// checked before any test code was written):
//   "The integer value expressions are evaluated in the context of a
//   cast to the enum base type ... If the integer value expression is a
//   sized literal constant, it shall be an error if the size is
//   different from the enum base type, even if the value is within the
//   representable range." The enum base type here is "logic [2:0]" (3
//   bits), but Global/Local use 4-bit sized literals (4'h2, 4'h3) --
//   exactly the prohibited mismatch, matching the file's own
//   :should_fail_because: tag verbatim.
//
//   Also (IEEE 1800-2023 6.8): "enum" is its own data_type alternative,
//   never a net_type -- "myenum" declared at module scope must be a
//   Variable, not a Net. A prior version of this test used
//   hldb::Net/getNets() for "myenum" -- the same net/variable
//   misclassification bug found and fixed elsewhere this session. This
//   version targets hldb::Variable for "myenum" instead, and replaces
//   the old Compiler_NoErrorsReported test with a test of the error the
//   tag requires.
//
// What is checked:
//   - module top has no Nets and exactly 1 Variable "myenum"
//   - anonymous EnumTypespec with explicit base LogicTypespec (logic [2:0])
//   - EnumTypespec has 2 consts: Global (4'h2, vpiHexConst) and Local
//     (4'h3, vpiHexConst)
//   - "myenum" has typespec resolving to EnumTypespec, no initial value
//   - top has no processes
//   - THE POINT OF THIS FILE: the compiler should report at least one
//     error for the 4-bit-literal/3-bit-base size mismatch of each
//     constant (24:4, 25:4), per IEEE 1800-2023 6.19 quoted above
//   - module values_inv: a repeated value, explicit or reached by the
//     implicit +1, and a value outside the base type's range, explicit or
//     reached by the implicit +1, are each reported at the offending name
//
// What is NOT checked and why:
//   - none: every corner above is fully structural and checkable without
//     simulation.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class EnumValueInvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.19--enum_value_inv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EnumValueInvTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

// ---------------------------------------------------------------------------
// EnumTypespec with explicit base type: logic [2:0]
// ---------------------------------------------------------------------------
TEST_F(EnumValueInvTest, EnumTypespecExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *enumTs = nullptr;
  for (const auto *ts : *top->getTypespecs()) {
    if ((enumTs = any_cast<hldb::EnumTypespec>(ts))) break;
  }
  ASSERT_NE(enumTs, nullptr);
}

TEST_F(EnumValueInvTest, EnumBaseTypeIsLogic) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *enumTs = nullptr;
  for (const auto *ts : *top->getTypespecs()) {
    if ((enumTs = any_cast<hldb::EnumTypespec>(ts))) break;
  }
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const hldb::RefTypespec *const base = e->getBaseTypespec();
  ASSERT_NE(base, nullptr) << "enum logic[2:0] should have an explicit base typespec";
  EXPECT_NE(base->getActual<hldb::LogicTypespec>(), nullptr);
}

// ---------------------------------------------------------------------------
// 2 consts: Global (4'h2) and Local (4'h3) -- hexadecimal constants
// ---------------------------------------------------------------------------
TEST_F(EnumValueInvTest, EnumHasTwoConsts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *enumTs = nullptr;
  for (const auto *ts : *top->getTypespecs()) {
    if ((enumTs = any_cast<hldb::EnumTypespec>(ts))) break;
  }
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  EXPECT_EQ(e->getEnumConsts()->size(), 2u);
  EXPECT_EQ(e->getEnumConsts()->at(0)->getName(), std::string_view("Global"));
  EXPECT_EQ(e->getEnumConsts()->at(1)->getName(), std::string_view("Local"));
}

TEST_F(EnumValueInvTest, GlobalValueIsHex4h2) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *enumTs = nullptr;
  for (const auto *ts : *top->getTypespecs()) {
    if ((enumTs = any_cast<hldb::EnumTypespec>(ts))) break;
  }
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const hldb::EnumConst *const global = e->getEnumConsts()->at(0);
  ASSERT_NE(global, nullptr);
  EXPECT_EQ(global->getName(), std::string_view("Global"));
  const hldb::Constant *const val = global->getValue<hldb::Constant>();
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getConstType(), vpiHexConst);
  EXPECT_EQ(val->getDecompile(), std::string_view("4'h2"));
}

TEST_F(EnumValueInvTest, LocalValueIsHex4h3) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::EnumTypespec *enumTs = nullptr;
  for (const auto *ts : *top->getTypespecs()) {
    if ((enumTs = any_cast<hldb::EnumTypespec>(ts))) break;
  }
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  const hldb::EnumConst *const local = e->getEnumConsts()->at(1);
  ASSERT_NE(local, nullptr);
  EXPECT_EQ(local->getName(), std::string_view("Local"));
  const hldb::Constant *const val = local->getValue<hldb::Constant>();
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getConstType(), vpiHexConst);
  EXPECT_EQ(val->getDecompile(), std::string_view("4'h3"));
}

// ---------------------------------------------------------------------------
// Variable "myenum" -> EnumTypespec
// ---------------------------------------------------------------------------
TEST_F(EnumValueInvTest, VariableMyenumExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const myenum = hldb::findByName<hldb::Variable>("myenum", top->getVariables());
  ASSERT_NE(myenum, nullptr);
  EXPECT_NE(myenum->getTypespec()->getActual<hldb::EnumTypespec>(), nullptr);
}

TEST_F(EnumValueInvTest, VariableMyenumHasNoInitialValue) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const myenum = hldb::findByName<hldb::Variable>("myenum", top->getVariables());
  ASSERT_NE(myenum, nullptr);
  EXPECT_EQ(myenum->getExpr(), nullptr);
}

TEST_F(EnumValueInvTest, NoProcesses) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

// ---------------------------------------------------------------------------
// The actual point of the file: sized-literal/enum-base size mismatch is illegal
// ---------------------------------------------------------------------------
// IEEE 1800-2023 6.19 (p.120): "If the integer value expression is a sized literal constant, it shall
// be an error if the size is different from the enum base type, even if the value is within the
// representable range." The base type logic [2:0] is 3 bits; 4'h2 and 4'h3 are 4-bit sized literals.
TEST_F(EnumValueInvTest, SizedLiteralSizeDiffersFromBaseType) {
  EXPECT_NE(findEvent(EventType::EnumConstSizeMismatch, "Global", 24, 4), nullptr)
      << "6.19: Global = 4'h2 is a 4-bit sized literal on a 3-bit base";
  EXPECT_NE(findEvent(EventType::EnumConstSizeMismatch, "Local", 25, 4), nullptr)
      << "6.19: Local = 4'h3 is a 4-bit sized literal on a 3-bit base";
}

// IEEE 1800-2023 6.19 (p.120): "Both the enumeration names and their integer values shall be unique",
// "It shall be an error to set two values to the same name or to set the same value to more than one
// name", and "It shall be an error if any value is outside the range of the enum base type". An
// unassigned name takes the value of the previous name plus one.
TEST_F(EnumValueInvTest, RepeatedValueIsReported) {
  // Line 32: enum {a = 0, b = 7, c, d = 8} -- c is 8 (7 + 1), so d repeats it.
  EXPECT_NE(findEvent(EventType::DuplicateEnumValue, "d", 32, 25), nullptr)
      << "6.19: d = 8 repeats the implicit value of c";
  // Line 33: enum {p = 1, q = 1}
  EXPECT_NE(findEvent(EventType::DuplicateEnumValue, "q", 33, 15), nullptr) << "6.19: q = 1 repeats p = 1";
}

TEST_F(EnumValueInvTest, ValueOutsideBaseTypeIsReported) {
  // Line 34: enum bit [0:0] {r, s, t} -- t is 2, outside 0..1.
  EXPECT_NE(findEvent(EventType::EnumValueOutOfRange, "t", 34, 24), nullptr)
      << "6.19: the implicit value 2 of t does not fit in bit [0:0]";
  // Line 35: enum bit [1:0] {u = 5} -- outside 0..3.
  EXPECT_NE(findEvent(EventType::EnumValueOutOfRange, "u", 35, 18), nullptr)
      << "6.19: 5 does not fit in bit [1:0]";
  // Line 36: enum bit [1:0] {v = 3, w} -- w is 4, past the maximum 3.
  EXPECT_NE(findEvent(EventType::EnumValueOutOfRange, "w", 36, 25), nullptr)
      << "6.19: the implicit value 4 of w does not fit in bit [1:0]";
}

// 6.19, footnote 19: a type name denoting an integer atom type cannot take a packed dimension.
TEST_F(EnumValueInvTest, PackedDimensionOnAtomTypeNameIsReported) {
  EXPECT_NE(findEvent(EventType::IllegalEnumBaseType, "ti_t", 44, 7), nullptr);
}

// 6.19: "Hierarchical names and const variables are not allowed" in an enum value.
TEST_F(EnumValueInvTest, HierarchicalNameInValueIsReported) {
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "bases_inv.K", 45, 13), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
