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

// Source under test: tests/Google/chapter-29/29.3--udp-prim-type.sv
//
//    8: primitive dff_before (output reg q, input clk, d);   // sequential
//   16: primitive and_before (output o, input a, b);          // combinational
//   24: module m(input clk, d, a, b, output q1, o1, q2, o2);
//   25:   dff_before u1 (q1, clk, d);
//   26:   and_before u2 (o1, a, b);
//   27:   dff_after u3 (q2, clk, d);
//   28:   and_after u4 (o2, a, b);
//   29: endmodule
//   31: primitive dff_after (output reg q, input clk, d);    // sequential
//   39: primitive and_after (output o, input a, b);           // combinational
//
// IEEE 1800-2023:
//   - Sec 29.3: a UDP whose table has a current-state field (output reg) is
//     sequential; one without it is combinational.
//   - Sec 29.8: udp_instantiation names its definition by udp_identifier.
//   - Sec 37.35 (diagram): a udp instance has a one-to-one vpiUdpDefn relation
//     to its udp defn, and every primitive has the vpiPrimType property.
//   - Sec 37.36 detail 2: vpiPrimType is vpiSeqPrim for sequential UDPs and
//     vpiCombPrim for combinational UDPs. A UDP instance's primitive type is
//     that of the definition it instantiates.
//   - Sec 3.13(a): UDP names live in the definitions name space, which is
//     global to the compilation, so u3/u4 instantiate UDPs declared after m
//     just as u1/u2 instantiate UDPs declared before it.
//
// Checked:
//   - Each definition has the primitive type its table gives it.
//   - Each instance names its definition (vpiUdpDefn) and has the same
//     primitive type, for UDPs declared before and after the instantiating
//     module.
//   - The file is legal: it compiles without errors.
//
// Legal UDP forms, module top and the UDPs before it (line 47 on):
//   - 29.2/29.3.1: a UDP has exactly one output, the first port, and one or more inputs.
//   - 29.3: Syntax 29-1 (non-ANSI and ANSI headers, attribute instances, end label); 29.3.2 requires
//     at least 10 inputs for combinational and 9 for sequential UDPs to be accepted.
//   - 29.3.6: the table symbols, in either case, in the fields they are permitted in.
//   - 29.4, 29.5, 29.6, 29.7, 29.9: the multiplexer, latch, D flip-flop, srff with an initial
//     statement and jk flip-flop of the examples; 29.6: unspecified transitions default to x.
//   - 29.8: instances with and without a name, with two delays, with a drive strength, several in one
//     statement, and an array of instances.
//   - 37.35/37.36: a UDP definition has its io decls, table entries, initial statement and
//     vpiPrimType (vpiCombPrim/vpiSeqPrim); a UDP instance has its terminals, delays and strengths.
//   Checked: the model of every definition and instance in top. The instance delays need a timescale
//   (-timescale=1ns/1ps in the .hlc).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/udp.h>
#include <hldb/udp_array.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string_view>

namespace hlc {

class UdpPrimTypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp-prim-type.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::UdpDefn *getDefinition(std::string_view name) {
    return (m_design == nullptr) ? nullptr : hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  static const hldb::Udp *getInstance(std::string_view name) {
    if (m_design == nullptr) return nullptr;
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::Udp>(name, module->getPrimitives());
  }

  // Checks that instance `instanceName` names the definition `definitionName` and has its primitive type,
  // `primType`.
  static void checkInstance(std::string_view instanceName, std::string_view definitionName, int32_t primType) {
    const hldb::UdpDefn *const definition = getDefinition(definitionName);
    ASSERT_NE(definition, nullptr) << "UDP definition '" << definitionName << "' not found";
    EXPECT_EQ(definition->getPrimType(), primType) << "37.36 detail 2: primitive type of " << definitionName;

    const hldb::Udp *const udp = getInstance(instanceName);
    ASSERT_NE(udp, nullptr) << "UDP instance '" << instanceName << "' not found in m";
    EXPECT_EQ(udp->getDefName(), definitionName);
    EXPECT_EQ(udp->getUdpDefn(), definition) << "37.35: vpiUdpDefn of " << instanceName;
    EXPECT_EQ(udp->getPrimType(), primType) << "37.36 detail 2: primitive type of " << instanceName;
  }

  static const hldb::Module *getTop() {
    return (m_design == nullptr) ? nullptr : hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  }

  static const hldb::Udp *getTopInstance(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Udp>(name, top->getPrimitives());
  }

  // Checks the primitive type, the ports (output first, then `inputs` inputs, in port-list order)
  // and the number of table rows of definition `name`.
  static void checkDefinition(std::string_view name, int32_t primType, size_t inputs, size_t rows) {
    const hldb::UdpDefn *const udp = getDefinition(name);
    ASSERT_NE(udp, nullptr) << "UDP definition '" << name << "' not found";
    EXPECT_EQ(udp->getPrimType(), primType) << "37.36 detail 2: primitive type of " << name;
    ASSERT_NE(udp->getIODecls(), nullptr);
    ASSERT_EQ(udp->getIODecls()->size(), inputs + 1) << "one output and " << inputs << " inputs";
    EXPECT_EQ(udp->getIODecls()->at(0)->getDirection(), vpiOutput) << "29.3.1: the output port is first";
    for (size_t i = 1; i <= inputs; ++i) {
      EXPECT_EQ(udp->getIODecls()->at(i)->getDirection(), vpiInput) << "port " << i << " of " << name;
    }
    ASSERT_NE(udp->getTableEntries(), nullptr);
    EXPECT_EQ(udp->getTableEntries()->size(), rows) << "table rows of " << name;
  }
};

TEST_F(UdpPrimTypeTest, SequentialUdpDeclaredBefore) { checkInstance("u1", "dff_before", vpiSeqPrim); }

TEST_F(UdpPrimTypeTest, CombinationalUdpDeclaredBefore) { checkInstance("u2", "and_before", vpiCombPrim); }

TEST_F(UdpPrimTypeTest, SequentialUdpDeclaredAfter) { checkInstance("u3", "dff_after", vpiSeqPrim); }

TEST_F(UdpPrimTypeTest, CombinationalUdpDeclaredAfter) { checkInstance("u4", "and_after", vpiCombPrim); }

TEST_F(UdpPrimTypeTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Legal UDP definitions and instances (29.2-29.9), module top of the fixture (lines 47-198).

TEST_F(UdpPrimTypeTest, CombinationalMultiplexer) {
  checkDefinition("multiplexer", vpiCombPrim, 3, 14);
  const hldb::UdpDefn *const udp = getDefinition("multiplexer");
  ASSERT_NE(udp, nullptr);
  EXPECT_EQ(udp->getIODecls()->at(0)->getName(), std::string_view("mux"));
  EXPECT_EQ(udp->getIODecls()->at(3)->getName(), std::string_view("dataB"));
  EXPECT_EQ(udp->getInitial(), nullptr) << "29.3.2: only a sequential UDP has an initial statement";
}

TEST_F(UdpPrimTypeTest, AbbreviatedMultiplexer) { checkDefinition("mux_abbrev", vpiCombPrim, 3, 6); }

TEST_F(UdpPrimTypeTest, LevelSensitiveLatch) { checkDefinition("latch", vpiSeqPrim, 2, 3); }

TEST_F(UdpPrimTypeTest, EdgeSensitiveFlipFlop) { checkDefinition("d_edge_ff", vpiSeqPrim, 2, 6); }

TEST_F(UdpPrimTypeTest, UnspecifiedTransitions) { checkDefinition("edge_unspec", vpiSeqPrim, 2, 2); }

TEST_F(UdpPrimTypeTest, MixedLevelAndEdgeEntries) { checkDefinition("jk_edge_ff", vpiSeqPrim, 5, 13); }

TEST_F(UdpPrimTypeTest, TableSymbols) { checkDefinition("symbols", vpiSeqPrim, 2, 9); }

TEST_F(UdpPrimTypeTest, MinimumInputCounts) {
  checkDefinition("and10", vpiCombPrim, 10, 2);
  checkDefinition("seq9", vpiSeqPrim, 9, 2);
}

TEST_F(UdpPrimTypeTest, InitialStatement) {
  checkDefinition("srff", vpiSeqPrim, 2, 5);
  const hldb::UdpDefn *const udp = getDefinition("srff");
  ASSERT_NE(udp, nullptr);
  const hldb::Initial *const initial = udp->getInitial();
  ASSERT_NE(initial, nullptr) << "37.36: the udp defn has its initial statement";
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr) << "29.7: the initial statement holds one procedural assignment";
  ASSERT_NE(assign->getLhs(), nullptr);
  EXPECT_EQ(assign->getLhs()->getName(), std::string_view("q")) << "29.7: it assigns the output port";
  const hldb::Constant *const value = assign->getRhs<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("1'b1"));
}

TEST_F(UdpPrimTypeTest, AttributeAndEndLabel) {
  checkDefinition("inv_lbl", vpiCombPrim, 1, 2);
  const hldb::UdpDefn *const udp = getDefinition("inv_lbl");
  ASSERT_NE(udp, nullptr);
  EXPECT_EQ(udp->getEndLabel(), std::string_view("inv_lbl"));
  ASSERT_NE(hldb::findByName<hldb::Attribute>("cell_kind", udp->getAttributes()), nullptr)
      << "the attribute instance before primitive belongs to the UDP";
}

TEST_F(UdpPrimTypeTest, NamedInstance) {
  const hldb::Udp *const udp = getTopInstance("m1");
  ASSERT_NE(udp, nullptr) << "UDP instance 'm1' not found in top";
  EXPECT_EQ(udp->getDefName(), std::string_view("multiplexer"));
  EXPECT_EQ(udp->getUdpDefn(), getDefinition("multiplexer"));
  ASSERT_NE(udp->getPrimTerms(), nullptr);
  ASSERT_EQ(udp->getPrimTerms()->size(), 4u) << "29.8: one terminal per UDP port";
  EXPECT_EQ(udp->getPrimTerms()->at(0)->getDirection(), vpiOutput);
  EXPECT_EQ(udp->getPrimTerms()->at(1)->getDirection(), vpiInput);
  EXPECT_EQ(udp->getPrimTerms()->at(3)->getTermIndex(), 3);
  EXPECT_EQ(udp->getStrength0(), vpiStrongDrive) << "28.3.2: default strengths strong0 and strong1";
  EXPECT_EQ(udp->getStrength1(), vpiStrongDrive);
  EXPECT_TRUE((udp->getDelays() == nullptr) || udp->getDelays()->empty());
}

TEST_F(UdpPrimTypeTest, UnnamedInstance) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getPrimitives(), nullptr);
  bool found = false;
  for (const hldb::Primitive *primitive : *top->getPrimitives()) {
    if (primitive->getName().empty() && (primitive->getAnyType() == hldb::AnyType::Udp)) {
      found = true;
      EXPECT_EQ(primitive->getDefName(), std::string_view("multiplexer"));
    }
  }
  EXPECT_TRUE(found) << "29.8: the instance name is optional";
}

TEST_F(UdpPrimTypeTest, InstanceWithTwoDelays) {
  const hldb::Udp *const udp = getTopInstance("ff1");
  ASSERT_NE(udp, nullptr) << "UDP instance 'ff1' not found in top";
  EXPECT_EQ(udp->getPrimType(), vpiSeqPrim);
  ASSERT_NE(udp->getDelays(), nullptr);
  ASSERT_EQ(udp->getDelays()->size(), 2u) << "29.8: delay2";
  EXPECT_EQ(udp->getDelays()->at(0)->getDecompile(), std::string_view("2"));
  EXPECT_EQ(udp->getDelays()->at(1)->getDecompile(), std::string_view("3"));
}

TEST_F(UdpPrimTypeTest, InstanceWithDriveStrength) {
  const hldb::Udp *const udp = getTopInstance("m2");
  ASSERT_NE(udp, nullptr) << "UDP instance 'm2' not found in top";
  EXPECT_EQ(udp->getStrength0(), vpiStrongDrive);
  EXPECT_EQ(udp->getStrength1(), vpiPullDrive);
  ASSERT_NE(udp->getDelays(), nullptr);
  ASSERT_EQ(udp->getDelays()->size(), 1u);
  EXPECT_EQ(udp->getDelays()->at(0)->getDecompile(), std::string_view("5"));
}

TEST_F(UdpPrimTypeTest, TwoInstancesInOneStatement) {
  for (std::string_view name : {std::string_view("l1"), std::string_view("l2")}) {
    const hldb::Udp *const udp = getTopInstance(name);
    ASSERT_NE(udp, nullptr) << "UDP instance '" << name << "' not found in top";
    EXPECT_EQ(udp->getUdpDefn(), getDefinition("latch"));
    ASSERT_NE(udp->getPrimTerms(), nullptr);
    EXPECT_EQ(udp->getPrimTerms()->size(), 3u);
  }
}

TEST_F(UdpPrimTypeTest, ArrayOfInstances) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::UdpArray *const array = hldb::findByName<hldb::UdpArray>("i5", top->getPrimitiveArrays());
  ASSERT_NE(array, nullptr) << "29.8: an optional range may be specified for an array of UDP instances";
  EXPECT_EQ(array->getUdpDefn(), getDefinition("inv_lbl"));
  ASSERT_NE(array->getRanges(), nullptr);
  ASSERT_EQ(array->getRanges()->size(), 1u);
  const hldb::Range *const range = array->getRanges()->at(0);
  ASSERT_NE(range->getLeftExpr(), nullptr);
  ASSERT_NE(range->getRightExpr(), nullptr);
  EXPECT_EQ(range->getLeftExpr()->getDecompile(), std::string_view("3"));
  EXPECT_EQ(range->getRightExpr()->getDecompile(), std::string_view("0"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
