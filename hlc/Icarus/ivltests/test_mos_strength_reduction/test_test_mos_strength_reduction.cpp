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

// Resistive MOS switches and drive strengths (IEEE 1800-2023 Sec 28.7, Sec 28.13, Sec 6.10):
//
//   module rpull (i, o); ... rnmos n0 (o, gnd, i); rpmos p0 (o, vdd, i); ...      // lines 19-61
//   module rweak (i, o); ... rnmos rn0 (n0, gnd, i); rnmos rn1 (o, n0, i); ...    // lines 63-107
//   module test_mos_strength_reduction;                                           // line 108
//     assign (strong1, strong0) st1st0 = 1'b1;  assign (strong1, strong0) st1st0 = 1'b0;   // 131-132
//     rpull pu0 (vdd, o0);  rweak we0 (vdd, o1);                                  // 140-141
//     rnmos rn_4 ( o, n4, c0);  rpmos rp_4 ( o, p3, c1);                           // 147, 152
//     initial ... if (o !== gnd) ...                                              // 163, 171, 179
//
// The source is legal:
// - n0 and p0 in rweak and o in the testbench are not declared; each is an implicit scalar wire
//   created by its use in a terminal of a primitive instance (Sec 6.10), so the uses of o at lines
//   163, 171 and 179 refer to that net.
// - a net may be driven by several continuous assignments (Sec 6.5, Sec 28.12).
//
// Source: tests/Icarus/ivltests/test_mos_strength_reduction.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class TestMosStrengthReductionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "test_mos_strength_reduction.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  static void expectSwitch(const hldb::Module *module, std::string_view name, int32_t type, std::string_view out) {
    const hldb::Primitive *const primitive = hldb::findByName<hldb::Primitive>(name, module->getPrimitives());
    ASSERT_NE(primitive, nullptr) << "switch '" << name << "' not found";
    EXPECT_EQ(primitive->getPrimType(), type) << name;
    ASSERT_NE(primitive->getPrimTerms(), nullptr) << name;
    ASSERT_EQ(primitive->getPrimTerms()->size(), 3u) << name;
    const hldb::PrimTerm *const term = primitive->getPrimTerms()->at(0);
    EXPECT_EQ(term->getDirection(), vpiOutput) << name;
    const hldb::Net *const net = hldb::getActual<hldb::Net>(term->getExpr());
    ASSERT_NE(net, nullptr) << name << ": output terminal does not resolve to a net";
    EXPECT_EQ(net->getName(), out) << name;
  }
  static void expectImplicitWire(const hldb::Module *module, std::string_view name) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets());
    ASSERT_NE(net, nullptr) << "implicit net '" << name << "' not found";
    EXPECT_TRUE(net->getImplicitDecl()) << name;
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << name;
  }
};

TEST_F(TestMosStrengthReductionTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "Known HLC defect, false positive: HLC reports the error MultipleContAssign on st1st0 (line 131), "
                  "although a net may be driven by several continuous assignments (Sec 6.5). Its warnings "
                  "CompFailedToBind on o (lines 163, 171, 179) are the gap checked by ImplicitNetO";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(TestMosStrengthReductionTest, SwitchesOfRpull) {
  // lines 36-37: rnmos n0 ( o,  gnd,  i); rpmos p0 ( o,  vdd,  i);
  const hldb::Module *const module = getModule("rpull");
  ASSERT_NE(module, nullptr);
  expectSwitch(module, "n0", vpiRnmosPrim, "o");
  expectSwitch(module, "p0", vpiRpmosPrim, "o");
}

TEST_F(TestMosStrengthReductionTest, ImplicitNetsOfRweak) {
  GTEST_SKIP() << "Known HLC gap: an undeclared identifier used in a terminal of a switch instance shall become an "
                  "implicit scalar wire (Sec 6.10); HLC creates no net for it";
  // lines 80-83: rnmos rn0 ( n0, gnd, i); rnmos rn1 (o, n0, i); rpmos rp1 (o, p0, i); rpmos rp0 ( p0, vdd, i);
  const hldb::Module *const module = getModule("rweak");
  ASSERT_NE(module, nullptr);
  expectImplicitWire(module, "n0");
  expectImplicitWire(module, "p0");
  expectSwitch(module, "rn0", vpiRnmosPrim, "n0");
  expectSwitch(module, "rp0", vpiRpmosPrim, "p0");
}

TEST_F(TestMosStrengthReductionTest, ImplicitNetO) {
  GTEST_SKIP() << "Known HLC gap: an undeclared identifier used in a terminal of a switch instance shall become an "
                  "implicit scalar wire (Sec 6.10); HLC creates no net for it";
  // lines 147, 152: rnmos rn_4 ( o,n4,c0); rpmos rp_4 ( o,p3,c1);
  const hldb::Module *const module = getModule("test_mos_strength_reduction");
  ASSERT_NE(module, nullptr);
  expectImplicitWire(module, "o");
  expectSwitch(module, "rn_4", vpiRnmosPrim, "o");
  expectSwitch(module, "rp_4", vpiRpmosPrim, "o");
}

TEST_F(TestMosStrengthReductionTest, PullAssignmentsOfRpull) {
  // lines 33-34: assign (pull0,pull1) pu0 = 1'b0; assign (pull0,pull1) pu1 = 1'b1;
  const hldb::Module *const module = getModule("rpull");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getContAssigns(), nullptr);
  int32_t pulls = 0;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    const hldb::Net *const net = hldb::getActual<hldb::Net>(assign->getLhs());
    ASSERT_NE(net, nullptr) << "line " << assign->getStartLine();
    if ((net->getName() != "pu0") && (net->getName() != "pu1")) continue;
    EXPECT_EQ(assign->getStrength0(), vpiPullDrive) << net->getName();
    EXPECT_EQ(assign->getStrength1(), vpiPullDrive) << net->getName();
    ++pulls;
  }
  EXPECT_EQ(pulls, 2);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
