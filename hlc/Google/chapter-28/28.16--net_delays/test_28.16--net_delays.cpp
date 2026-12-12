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

// IEEE 1800-2023 Sec 28.16: net delays give the time from a driver change to the net update; up to
// three values (rise, fall, turn-off), each of which may be min:typ:max (Sec 28.16.1). The default
// delay is zero. Example 2, tri_latch: tri qout, nqout; not #5 n1; nand #(3,5) n2, n3;
// nand #(12,15) n4, n5; bufif1 #(3,7,13) q_drive, nq_drive. Checked: the delay values of each net
// and assignment, no delay on w0; in tri_latch, the tri nets, every gate's delays and terminals.
// Source: tests/Google/chapter-28/28.16--net_delays.sv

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

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class NetDelaysTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.16--net_delays.hlc"}); }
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

  // Named gate or switch instance 'name' of module 'mod'.
  static const hldb::Primitive *getPrim(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Primitive>(name, m->getPrimitives());
  }

  // Text of a constant, a reference, or a min:typ:max expression.
  static std::string exprText(const hldb::Any *expr) {
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(expr)) return std::string(c->getDecompile());
    if (const hldb::RefObj *const r = any_cast<hldb::RefObj>(expr)) return std::string(r->getName());
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiMinTypMaxOp) && (op->getOperands() != nullptr)) {
        std::string text;
        for (const hldb::Any *const o : *op->getOperands()) text += (text.empty() ? "" : ":") + exprText(o);
        return text;
      }
    }
    return "?";
  }

  // The delay expressions of a primitive, as text, in order.
  static std::vector<std::string> delays(const hldb::Primitive *p) {
    std::vector<std::string> result;
    if ((p == nullptr) || (p->getDelays() == nullptr)) return result;
    for (const hldb::Any *const d : *p->getDelays()) result.emplace_back(exprText(d));
    return result;
  }

  // Terminals of 'p' in order: the declaration each refers to (empty name: not checked) and its direction.
  static void expectTerms(const hldb::Primitive *p, std::string_view mod,
                          const std::vector<std::pair<std::string_view, int32_t>> &terms) {
    ASSERT_NE(p, nullptr);
    ASSERT_NE(p->getPrimTerms(), nullptr) << p->getName();
    ASSERT_EQ(p->getPrimTerms()->size(), terms.size()) << p->getName();
    for (size_t i = 0; i < terms.size(); ++i) {
      const hldb::PrimTerm *const term = p->getPrimTerms()->at(i);
      EXPECT_EQ(term->getTermIndex(), static_cast<int32_t>(i)) << p->getName() << " terminal " << i;
      EXPECT_EQ(term->getDirection(), terms[i].second) << p->getName() << " terminal " << i;
      if (!terms[i].first.empty()) {
        const hldb::Any *const decl = getDecl(mod, terms[i].first);
        ASSERT_NE(decl, nullptr) << terms[i].first;
        EXPECT_EQ(rootActual(term->getExpr()), decl) << p->getName() << " terminal " << i;
      }
    }
  }

  // The values of a net or continuous-assignment delay, as text: a list of values, or a single value.
  static std::vector<std::string> delayList(const hldb::Any *expr) {
    std::vector<std::string> result;
    if (expr == nullptr) return result;
    if (const hldb::DelayTerm *const dt = any_cast<hldb::DelayTerm>(expr)) {
      if (dt->getValues() != nullptr) {
        for (const hldb::Any *const v : *dt->getValues()) result.emplace_back(exprText(v));
      }
      return result;
    }
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiListOp) && (op->getOperands() != nullptr)) {
        for (const hldb::Any *const o : *op->getOperands()) result.emplace_back(exprText(o));
        return result;
      }
    }
    result.emplace_back(exprText(expr));
    return result;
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

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// CHK1: delay values of each net, in order.
TEST_F(NetDelaysTest, NetDelays) {
  const std::vector<std::pair<const char *, std::vector<std::string>>> cases = {
      {"w1", {"5"}}, {"w2", {"1", "2"}}, {"w3", {"1", "2", "3"}}, {"w4", {"1:2:3", "4:5:6", "7:8:9"}}};
  for (const auto &c : cases) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", c.first));
    ASSERT_NE(n, nullptr) << c.first;
    EXPECT_EQ(delayList(n->getDelay()), c.second) << c.first;
  }
}

// CHK2: "the default delay shall be zero when no delay specification is given".
TEST_F(NetDelaysTest, NoNetDelay) {
  const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", "w0"));
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getDelay(), nullptr);
}

// CHK3: assign #(4, 5, 6) w5 = a; the delay is on the assignment, not on the net.
TEST_F(NetDelaysTest, AssignDelay) {
  const hldb::ContAssign *const ca = getAssign("top", "w5");
  ASSERT_NE(ca, nullptr);
  EXPECT_EQ(delayList(ca->getDelay()), std::vector<std::string>({"4", "5", "6"}));
  const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", "w5"));
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getDelay(), nullptr);
}

// CHK4: qout and nqout are tri nets.
TEST_F(NetDelaysTest, TriLatchNets) {
  for (const char *const name : {"qout", "nqout"}) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("tri_latch", name));
    ASSERT_NE(n, nullptr) << name;
    EXPECT_EQ(n->getNetType(), vpiTri) << name;
  }
}

// CHK4: every gate's type and delays.
TEST_F(NetDelaysTest, TriLatchGateDelays) {
  const std::vector<std::tuple<const char *, int32_t, std::vector<std::string>>> cases = {
      {"n1", vpiNotPrim, {"5"}},
      {"n2", vpiNandPrim, {"3", "5"}},
      {"n3", vpiNandPrim, {"3", "5"}},
      {"n4", vpiNandPrim, {"12", "15"}},
      {"n5", vpiNandPrim, {"12", "15"}},
      {"q_drive", vpiBufif1Prim, {"3", "7", "13"}},
      {"nq_drive", vpiBufif1Prim, {"3", "7", "13"}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("tri_latch", std::get<0>(c));
    ASSERT_NE(p, nullptr) << std::get<0>(c);
    EXPECT_EQ(p->getPrimType(), std::get<1>(c)) << std::get<0>(c);
    EXPECT_EQ(delays(p), std::get<2>(c)) << std::get<0>(c);
  }
}

// CHK4: every gate's terminals; the declared nets (ports) are checked by reference, the implicit
// ones only by position and direction.
TEST_F(NetDelaysTest, TriLatchTerminals) {
  expectTerms(getPrim("tri_latch", "n1"), "tri_latch", {{"", vpiOutput}, {"data", vpiInput}});
  expectTerms(getPrim("tri_latch", "n2"), "tri_latch", {{"", vpiOutput}, {"data", vpiInput}, {"clock", vpiInput}});
  expectTerms(getPrim("tri_latch", "n3"), "tri_latch", {{"", vpiOutput}, {"", vpiInput}, {"clock", vpiInput}});
  expectTerms(getPrim("tri_latch", "n4"), "tri_latch", {{"", vpiOutput}, {"", vpiInput}, {"", vpiInput}});
  expectTerms(getPrim("tri_latch", "n5"), "tri_latch", {{"", vpiOutput}, {"", vpiInput}, {"", vpiInput}});
  expectTerms(getPrim("tri_latch", "q_drive"), "tri_latch",
              {{"qout", vpiOutput}, {"", vpiInput}, {"enable", vpiInput}});
  expectTerms(getPrim("tri_latch", "nq_drive"), "tri_latch",
              {{"nqout", vpiOutput}, {"", vpiInput}, {"enable", vpiInput}});
}

// CHK4: Sec 6.10: an undeclared identifier in the terminal list of a primitive instance is an implicit
// scalar net of the default net type: ndata, wa, wb, q and nq. HLC compiles the design without
// elaborating it, so no net is declared for them: each terminal is a reference by that name, bound
// to nothing, and the module declares no net or variable of that name.
TEST_F(NetDelaysTest, TriLatchImplicitNets) {
  const hldb::Module *const m = getModule("tri_latch");
  ASSERT_NE(m, nullptr);
  for (const char *const name : {"ndata", "wa", "wb", "q", "nq"}) {
    EXPECT_EQ(hldb::findByName<hldb::Net>(name, m->getNets()), nullptr) << name;
    EXPECT_EQ(hldb::findByName<hldb::Variable>(name, m->getVariables()), nullptr) << name;
  }
  const std::pair<const char *, std::vector<const char *>> cases[] = {
      {"n1", {"ndata", ""}},     {"n2", {"wa", "", ""}},     {"n3", {"wb", "ndata", ""}}, {"n4", {"q", "nq", "wa"}},
      {"n5", {"nq", "q", "wb"}}, {"q_drive", {"", "q", ""}}, {"nq_drive", {"", "nq", ""}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("tri_latch", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    ASSERT_NE(p->getPrimTerms(), nullptr) << c.first;
    ASSERT_EQ(p->getPrimTerms()->size(), c.second.size()) << c.first;
    for (size_t i = 0; i < c.second.size(); ++i) {
      if (std::string_view(c.second[i]).empty()) continue;  // A declared net, checked in TriLatchTerminals.
      const hldb::RefObj *const ref = p->getPrimTerms()->at(i)->getExpr<hldb::RefObj>();
      ASSERT_NE(ref, nullptr) << c.first << " terminal " << i;
      EXPECT_EQ(ref->getName(), std::string_view(c.second[i])) << c.first << " terminal " << i;
      EXPECT_EQ(ref->getActual(), nullptr) << c.first << " terminal " << i;
    }
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(NetDelaysTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
