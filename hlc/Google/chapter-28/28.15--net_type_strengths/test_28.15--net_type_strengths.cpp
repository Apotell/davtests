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

// IEEE 1800-2023 Sec 28.15: tri0, tri1, supply0 and supply1 nets generate signals with specific
// strengths (tri0/tri1: value 0/1 with pull strength when undriven; supply0/supply1: supply
//   strength).
// Sec 28.15.2: a trireg net's charge strength is large, medium or small, "specified by the user in
//   the
// net declaration. The default shall be medium." Checked: each net type, and the charge strength of
// each trireg (VPI charge constants). The driven strengths need simulation and are not checked.
// Source: tests/Google/chapter-28/28.15--net_type_strengths.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/bit_typespec.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/delay_term.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/gate.h>
#include <hldb/gate_array.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/primitive_array.h>
#include <hldb/range.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/switch_array.h>
#include <hldb/switch_tran.h>
#include <hldb/typedef.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <utility>

namespace hlc {

class NetTypeStrengthsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.15--net_type_strengths.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Net, variable or port 'name' declared in module 'mod'.
  static const hldb::Any *getDecl(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    if (m == nullptr) return nullptr;
    if (const hldb::Net *const n = hldb::findByName<hldb::Net>(name, m->getNets())) return n;
    if (const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, m->getVariables())) return v;
    return hldb::findByName<hldb::Port>(name, m->getPorts());
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// CHK1-CHK3: net types.
TEST_F(NetTypeStrengthsTest, NetTypes) {
  const std::pair<const char *, int32_t> cases[] = {{"pd", vpiTri0},     {"pu", vpiTri1},      {"gnd", vpiSupply0},
                                                    {"vcc", vpiSupply1}, {"tdflt", vpiTriReg}, {"tl", vpiTriReg},
                                                    {"tm", vpiTriReg},   {"ts", vpiTriReg}};
  for (const auto &c : cases) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", c.first));
    ASSERT_NE(n, nullptr) << c.first;
    EXPECT_EQ(n->getNetType(), c.second) << c.first;
  }
}

// CHK3: charge strengths (large, medium, small).
TEST_F(NetTypeStrengthsTest, ChargeStrengths) {
  const std::pair<const char *, int32_t> cases[] = {
      {"tl", vpiLargeCharge}, {"tm", vpiMediumCharge}, {"ts", vpiSmallCharge}};
  for (const auto &c : cases) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", c.first));
    ASSERT_NE(n, nullptr) << c.first;
    EXPECT_EQ(n->getChargeStrength(), c.second) << c.first;
  }
}

// CHK3: "The default shall be medium."
TEST_F(NetTypeStrengthsTest, DefaultChargeStrengthIsMedium) {
  const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", "tdflt"));
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getChargeStrength(), vpiMediumCharge);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(NetTypeStrengthsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
