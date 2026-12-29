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

// Tests for 6--net-and-integer-types-legal.sv: legal declarations of nets, vectors and integer types.
//
// Checked: the file compiles without errors, and each declaration gets the net type, strength and
// data type the standard gives it:
//   - 6.3.1, 6.11.2: logic is a 4-state type, bit a 2-state type
//   - 6.3.2.1: charge strength of a trireg (small, large, medium by default) and its decay delay
//   - 6.3.2.2: drive strength on a net declaration assignment
//   - 6.6, Table 6-1: every built-in net type keyword
//   - 6.7.1: a net of a 4-state integral type, of a packed structure, and a fixed-size unpacked array
//   - 6.9, 6.9.1: a scalar has no range; negative and ascending bounds; signed vectors; a 65536-bit
//     vector
//   - 6.10: a non-ANSI port with no other declaration is a net of the default net type, also after
//     `default_nettype
//   - 6.11, Table 6-8: widths and signedness of the integer types; reg is logic
//
// NOT CHECKED: values on the nets (resolution of drivers, charge decay, initial values z and x);
// these happen at simulation.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/bit_typespec.h>
#include <hldb/byte_typespec.h>
#include <hldb/design.h>
#include <hldb/int_typespec.h>
#include <hldb/integer_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/long_int_typespec.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/range.h>
#include <hldb/short_int_typespec.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/time_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class NetAndIntegerTypesLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6--net-and-integer-types-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Net *getNet(std::string_view name, std::string_view module = "top") {
    const hldb::Module *const m = getModule(module);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Net>(name, m->getNets());
  }

  static const hldb::Variable *getVariable(std::string_view name) {
    const hldb::Module *const m = getModule("top");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, m->getVariables());
  }

  // The single range of a logic vector variable, as written.
  static void expectRange(std::string_view name, std::string_view left, std::string_view right) {
    const hldb::Variable *const v = getVariable(name);
    ASSERT_NE(v, nullptr) << name;
    const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(v);
    ASSERT_NE(ts, nullptr) << name;
    ASSERT_NE(ts->getRanges(), nullptr) << name;
    ASSERT_EQ(ts->getRanges()->size(), 1u) << name;
    const hldb::Range *const range = ts->getRanges()->front();
    ASSERT_NE(range->getLeftExpr(), nullptr) << name;
    ASSERT_NE(range->getRightExpr(), nullptr) << name;
    EXPECT_EQ(range->getLeftExpr()->getDecompile(), left) << name;
    EXPECT_EQ(range->getRightExpr()->getDecompile(), right) << name;
  }
};

TEST_F(NetAndIntegerTypesLegalTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(NetAndIntegerTypesLegalTest, FourStateAndTwoStateTypes) {
  // 6.3.1: "The name of the basic 4-state data type is logic."; 6.11.2: "The other types do not
  // have unknown values and are called 2-state types, for example, bit and int."
  ASSERT_NE(getVariable("l4"), nullptr);
  ASSERT_NE(getVariable("b2"), nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::LogicTypespec>(getVariable("l4")), nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::BitTypespec>(getVariable("b2")), nullptr);
}

TEST_F(NetAndIntegerTypesLegalTest, TriregChargeStrengths) {
  // 6.3.2.1: "The default charge strength of a trireg net shall be medium."; trireg (small) and
  // trireg (large) #(0,0,50) as in the examples of 6.3.2.1.
  const hldb::Net *const def = getNet("tr_def");
  const hldb::Net *const small = getNet("tr_small");
  const hldb::Net *const large = getNet("tr_large");
  ASSERT_NE(def, nullptr);
  ASSERT_NE(small, nullptr);
  ASSERT_NE(large, nullptr);
  EXPECT_EQ(def->getNetType(), vpiTriReg);
  EXPECT_EQ(def->getChargeStrength(), vpiMediumCharge);
  EXPECT_EQ(small->getChargeStrength(), vpiSmallCharge);
  EXPECT_EQ(large->getChargeStrength(), vpiLargeCharge);
  const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(small);
  ASSERT_NE(ts, nullptr);
  EXPECT_TRUE(ts->getSigned());
  EXPECT_NE(large->getDelay(), nullptr) << "the charge decay time is part of the delay (6.3.2.1)";
}

TEST_F(NetAndIntegerTypesLegalTest, DriveStrengthOnNetDeclarationAssignment) {
  // 6.3.2.2: "The drive strength specification allows a continuous assignment to be placed on a net
  // in the same statement that declares that net." -- wire (strong0, weak1) ds = 1'b1;
  const hldb::Net *const ds = getNet("ds");
  ASSERT_NE(ds, nullptr);
  EXPECT_TRUE(ds->getNetDeclAssign());
  EXPECT_EQ(ds->getStrength0(), vpiStrongDrive);
  EXPECT_EQ(ds->getStrength1(), vpiWeakDrive);
}

TEST_F(NetAndIntegerTypesLegalTest, BuiltInNetTypes) {
  // 6.6, Table 6-1: the built-in net types.
  const struct {
    std::string_view m_name;
    int32_t m_netType;
  } nets[] = {{"w", vpiWire},    {"t", vpiTri},      {"uw", vpiUwire},  {"wa", vpiWand},
              {"ta", vpiTriAnd}, {"wo", vpiWor},     {"tor", vpiTriOr}, {"t0", vpiTri0},
              {"t1", vpiTri1},   {"s0", vpiSupply0}, {"s1", vpiSupply1}};
  for (const auto &n : nets) {
    const hldb::Net *const net = getNet(n.m_name);
    ASSERT_NE(net, nullptr) << n.m_name;
    EXPECT_EQ(net->getNetType(), n.m_netType) << n.m_name;
  }
}

TEST_F(NetAndIntegerTypesLegalTest, NetDataTypes) {
  // 6.7.1: "A valid data type for a net shall be one of the following: a) A 4-state integral type,
  // including, for example, a packed array or packed structure ... b) A fixed-size unpacked array
  // or unpacked structure or union, where each element has a valid data type for a net."
  const hldb::LogicTypespec *const wl = hldb::getTypespec<hldb::LogicTypespec>(getNet("wl"));
  ASSERT_NE(wl, nullptr);
  EXPECT_TRUE(wl->getVector());
  const hldb::StructTypespec *const memsig = hldb::getTypespec<hldb::StructTypespec>(getNet("memsig"));
  ASSERT_NE(memsig, nullptr);
  ASSERT_NE(memsig->getStruct(), nullptr);
  EXPECT_TRUE(memsig->getStruct()->getPacked());
  const hldb::ArrayTypespec *const wu = hldb::getTypespec<hldb::ArrayTypespec>(getNet("wu"));
  ASSERT_NE(wu, nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::LogicTypespec>(wu->getElemTypespec()), nullptr);
}

TEST_F(NetAndIntegerTypesLegalTest, ScalarHasNoRange) {
  // 6.9: "A data object declared as reg, logic, or bit ... without a range specification shall be
  // considered 1-bit wide and is known as a scalar."
  const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(getVariable("scalar"));
  ASSERT_NE(ts, nullptr);
  EXPECT_TRUE((ts->getRanges() == nullptr) || ts->getRanges()->empty());
}

TEST_F(NetAndIntegerTypesLegalTest, VectorBounds) {
  // 6.9.1: "The msb and lsb constant expressions ... may be any integer value -- positive, negative,
  // or zero. ... The lsb value may be greater than, equal to, or less than the msb value."
  expectRange("neg", "-1", "4");
  expectRange("asc", "0", "7");
  // "Vectors of reg, logic, and bit types shall be treated as unsigned quantities, unless declared
  // to be signed"
  const hldb::LogicTypespec *const sv = hldb::getTypespec<hldb::LogicTypespec>(getVariable("sv"));
  ASSERT_NE(sv, nullptr);
  EXPECT_TRUE(sv->getSigned());
  const hldb::LogicTypespec *const neg = hldb::getTypespec<hldb::LogicTypespec>(getVariable("neg"));
  ASSERT_NE(neg, nullptr);
  EXPECT_FALSE(neg->getSigned());
  // "the limit shall be at least 65 536 (2**16) bits."
  const hldb::BitTypespec *const wide = hldb::getTypespec<hldb::BitTypespec>(getVariable("wide"));
  ASSERT_NE(wide, nullptr);
  ASSERT_NE(wide->getRanges(), nullptr);
  ASSERT_EQ(wide->getRanges()->size(), 1u);
  EXPECT_EQ(wide->getRanges()->front()->getLeftExpr()->getDecompile(), std::string_view("65535"));
}

TEST_F(NetAndIntegerTypesLegalTest, IntegerTypes) {
  // 6.11, Table 6-8, and 6.8: "The byte, shortint, int, integer, and longint types are signed types
  // by default."
  const hldb::ShortIntTypespec *const si = hldb::getTypespec<hldb::ShortIntTypespec>(getVariable("si"));
  const hldb::IntTypespec *const i = hldb::getTypespec<hldb::IntTypespec>(getVariable("i"));
  const hldb::LongIntTypespec *const li = hldb::getTypespec<hldb::LongIntTypespec>(getVariable("li"));
  const hldb::ByteTypespec *const by = hldb::getTypespec<hldb::ByteTypespec>(getVariable("by"));
  const hldb::IntegerTypespec *const ig = hldb::getTypespec<hldb::IntegerTypespec>(getVariable("ig"));
  ASSERT_NE(si, nullptr);
  ASSERT_NE(i, nullptr);
  ASSERT_NE(li, nullptr);
  ASSERT_NE(by, nullptr);
  ASSERT_NE(ig, nullptr);
  EXPECT_TRUE(si->getSigned());
  EXPECT_TRUE(i->getSigned());
  EXPECT_TRUE(li->getSigned());
  EXPECT_TRUE(by->getSigned());
  EXPECT_TRUE(ig->getSigned());
  // time: "4-state data type, 64-bit unsigned integer"
  EXPECT_NE(hldb::getTypespec<hldb::TimeTypespec>(getVariable("tm")), nullptr);
  // int unsigned: explicitly unsigned.
  const hldb::IntTypespec *const iu = hldb::getTypespec<hldb::IntTypespec>(getVariable("iu"));
  ASSERT_NE(iu, nullptr);
  EXPECT_FALSE(iu->getSigned());
  // 6.11.2: "logic and reg denote the same type."
  EXPECT_NE(hldb::getTypespec<hldb::LogicTypespec>(getVariable("rg")), nullptr);
}

TEST_F(NetAndIntegerTypesLegalTest, NonAnsiPortsAreImplicitNets) {
  // 6.10: "If an identifier is used in a port expression declaration, then an implicit net of
  // default net type shall be assumed, with the vector width of the port expression declaration."
  const hldb::Net *const pa = getNet("pa", "nonansi");
  const hldb::Net *const pb = getNet("pb", "nonansi");
  ASSERT_NE(pa, nullptr);
  ASSERT_NE(pb, nullptr);
  EXPECT_EQ(pa->getNetType(), vpiWire);
  EXPECT_EQ(pb->getNetType(), vpiWire);
  const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(pa);
  ASSERT_NE(ts, nullptr);
  ASSERT_NE(ts->getRanges(), nullptr);
  EXPECT_EQ(ts->getRanges()->size(), 1u);
  // 22.8: `default_nettype tri1 makes tri1 the default net type of the implicit net.
  const hldb::Net *const px = getNet("px", "nonansi_tri1");
  ASSERT_NE(px, nullptr);
  EXPECT_EQ(px->getNetType(), vpiTri1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
