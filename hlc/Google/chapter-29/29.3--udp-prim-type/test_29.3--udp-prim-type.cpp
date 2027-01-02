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

// Suite UdpExternTest (29.3--udp-extern.hlc, fixture tests/Google/chapter-29/29.3--udp-extern.sv): an
// extern UDP declaration with a non-ANSI header and its (.*) definition are one UDP (29.3, 23.5).
//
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

// -------------------------------------------------------------------------------------------------
// Tests for 29.3--udp-extern.sv: an extern UDP declaration with a non-ANSI header, followed by the
// definition that uses (.*) for its ports.
//
// IEEE 1800-2023:
//   - 29.3, Syntax 29-1: udp_declaration includes "extern udp_nonansi_declaration" and
//     "primitive udp_identifier ( . * ) ; { udp_port_declaration } udp_body endprimitive".
//   - 23.5: ".* as the ports ... shall be equivalent to placing the ports ... of the extern
//     declaration" on the definition, so the pair is one UDP, primitive ext_nonansi (o, a, b).
//   - 37.35/37.36: the instance has the udp defn, with its io decls and table entries.
//
// Checked: the design has one definition named ext_nonansi, and the instance u1 refers to it, with
// the ports and rows of the (.*) definition.

class UdpExternTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp-extern.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpExternTest, ExternNonAnsiDeclarationAndDefinitionAreOneUdp) {
  GTEST_SKIP() << "HLC rejects an extern UDP declaration with a non-ANSI header and reports its (.*) "
                  "definition as a second definition (IEEE 1800-2023 29.3, 23.5)";
  ASSERT_NE(m_design, nullptr);
  ASSERT_NE(m_design->getAllUdps(), nullptr);
  size_t count = 0;
  for (const hldb::UdpDefn *udp : *m_design->getAllUdps()) {
    if (udp->getName() == std::string_view("ext_nonansi")) ++count;
  }
  EXPECT_EQ(count, 1u) << "the extern declaration and the (.*) definition are one UDP";

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Udp *const u1 = hldb::findByName<hldb::Udp>("u1", top->getPrimitives());
  ASSERT_NE(u1, nullptr);
  const hldb::UdpDefn *const definition = u1->getUdpDefn();
  ASSERT_NE(definition, nullptr);
  EXPECT_EQ(definition->getPrimType(), vpiCombPrim);
  ASSERT_NE(definition->getIODecls(), nullptr);
  ASSERT_EQ(definition->getIODecls()->size(), 3u);
  EXPECT_EQ(definition->getIODecls()->at(0)->getName(), std::string_view("o"));
  EXPECT_EQ(definition->getIODecls()->at(0)->getDirection(), vpiOutput);
  EXPECT_EQ(definition->getIODecls()->at(1)->getDirection(), vpiInput);
  EXPECT_EQ(definition->getIODecls()->at(2)->getDirection(), vpiInput);
  ASSERT_NE(definition->getTableEntries(), nullptr);
  EXPECT_EQ(definition->getTableEntries()->size(), 3u);
}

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
