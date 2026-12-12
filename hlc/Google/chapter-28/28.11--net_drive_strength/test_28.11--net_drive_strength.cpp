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

// IEEE 1800-2023 Sec 28.11: a strength has a strength0 part (supply0 strong0 pull0 weak0 highz0)
//   and a
// strength1 part (supply1 strong1 pull1 weak1 highz1). Sec 10.3.4: a drive strength can be given in
//   a
// net declaration assignment or after assign, in either order; "If drive strength is not specified,
// it shall default to (strong1, strong0)." Checked: strength0/strength1 of each assignment (VPI
//   drive
// constants, vpiHiZ for highz), that w1..w3 are net declaration assignments, and the default.
// Source: tests/Google/chapter-28/28.11--net_drive_strength.sv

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
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class NetDriveStrengthTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.11--net_drive_strength.hlc"}); }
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

  // Strips every select and returns what the innermost reference is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return nullptr;
    }
    return nullptr;
  }

  // The continuous assignment (or net declaration assignment) of module 'mod' whose left side is 'lhs'.
  static const hldb::ContAssign *getAssign(std::string_view mod, std::string_view lhs) {
    const hldb::Module *const m = getModule(mod);
    const hldb::Any *const decl = getDecl(mod, lhs);
    if ((m == nullptr) || (decl == nullptr)) return nullptr;
    if (m->getContAssigns() != nullptr) {
      for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
        if (rootActual(ca->getLhs()) == decl) return ca;
      }
    }
    if (const hldb::Net *const n = any_cast<hldb::Net>(decl)) {
      if ((n->getContAssigns() != nullptr) && !n->getContAssigns()->empty()) return n->getContAssigns()->front();
    }
    return nullptr;
  }

  // 'expr' refers (through any selects) to the declaration 'name' of module 'mod', which must exist.
  static ::testing::AssertionResult refersTo(const hldb::Any *expr, std::string_view mod, std::string_view name) {
    const hldb::Any *const decl = getDecl(mod, name);
    if (decl == nullptr) return ::testing::AssertionFailure() << "no declaration '" << name << "' in " << mod;
    if (rootActual(expr) != decl) return ::testing::AssertionFailure() << "does not refer to '" << name << "'";
    return ::testing::AssertionSuccess();
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// CHK3/CHK4: strength0 and strength1 of the assign statements; the default is (strong1, strong0).
TEST_F(NetDriveStrengthTest, AssignStrengths) {
  const std::vector<std::tuple<const char *, int32_t, int32_t>> cases = {
      {"w4", vpiWeakDrive, vpiStrongDrive}, {"w5", vpiHiZ, vpiPullDrive}, {"w6", vpiStrongDrive, vpiStrongDrive}};
  for (const auto &c : cases) {
    const hldb::ContAssign *const ca = getAssign("top", std::get<0>(c));
    ASSERT_NE(ca, nullptr) << std::get<0>(c);
    EXPECT_FALSE(ca->getNetDeclAssign()) << std::get<0>(c);
    EXPECT_EQ(ca->getStrength0(), std::get<1>(c)) << std::get<0>(c);
    EXPECT_EQ(ca->getStrength1(), std::get<2>(c)) << std::get<0>(c);
  }
}

// CHK3/CHK4: the right-hand sides refer to a or b.
TEST_F(NetDriveStrengthTest, AssignRightHandSides) {
  const std::pair<const char *, const char *> cases[] = {{"w4", "a"}, {"w5", "b"}, {"w6", "a"}};
  for (const auto &c : cases) {
    const hldb::ContAssign *const ca = getAssign("top", c.first);
    ASSERT_NE(ca, nullptr) << c.first;
    EXPECT_TRUE(refersTo(ca->getRhs(), "top", c.second)) << c.first;
  }
}

// CHK1/CHK2: the value of each net declaration assignment refers to a or b.
TEST_F(NetDriveStrengthTest, NetDeclValues) {
  const std::pair<const char *, const char *> cases[] = {{"w1", "a"}, {"w2", "b"}, {"w3", "a"}};
  for (const auto &c : cases) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", c.first));
    ASSERT_NE(n, nullptr) << c.first;
    EXPECT_TRUE(refersTo(n->getValue(), "top", c.second)) << c.first;
  }
}

// CHK1/CHK2: a net declaration assignment (Sec 10.3.1) is modeled on the net itself: the net is
// flagged as having one and carries the value and the drive strength written in the declaration
// (Sec 10.3.4, 28.11).
TEST_F(NetDriveStrengthTest, NetDeclAssignStrengths) {
  const std::vector<std::tuple<const char *, int32_t, int32_t>> cases = {
      {"w1", vpiStrongDrive, vpiWeakDrive}, {"w2", vpiPullDrive, vpiSupplyDrive}, {"w3", vpiStrongDrive, vpiHiZ}};
  for (const auto &c : cases) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", std::get<0>(c)));
    ASSERT_NE(n, nullptr) << std::get<0>(c);
    EXPECT_TRUE(n->getNetDeclAssign()) << std::get<0>(c);
    EXPECT_NE(n->getValue(), nullptr) << std::get<0>(c);
    EXPECT_EQ(n->getStrength0(), std::get<1>(c)) << std::get<0>(c);
    EXPECT_EQ(n->getStrength1(), std::get<2>(c)) << std::get<0>(c);
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(NetDriveStrengthTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
