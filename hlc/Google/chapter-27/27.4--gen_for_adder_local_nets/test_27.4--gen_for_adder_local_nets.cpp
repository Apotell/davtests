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

// IEEE 1800-2023 Sec 27.4, Example 4: the same ripple adder, but nets t1, t2 and t3 are declared
// inside loop generate block bitnum, so each block instance has its own nets (Sec 27.3: the
// block "brings the objects ... within the block into existence"). The gates in the block
// connect to these block nets and to the module's a, b, c and sum.
// Source: tests/Google/chapter-27/27.4--gen_for_adder_local_nets.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gate.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenForAdderLocalNetsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_adder_local_nets.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The index-th generate construct written directly in module 'name' (in textual order).
  template <typename T>
  static const T *genStmt(std::string_view name, size_t index) {
    const hldb::Module *const m = getModule(name);
    if ((m == nullptr) || (m->getGenStmts() == nullptr) || (index >= m->getGenStmts()->size())) return nullptr;
    return any_cast<T>(m->getGenStmts()->at(index));
  }

  // What the reference at the root of a (possibly nested) select is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while ((expr != nullptr) && (expr->getAnyType() != hldb::AnyType::RefObj)) {
      const hldb::Select *const sel = any_cast<hldb::Select>(expr);
      if (sel == nullptr) return nullptr;
      expr = sel->getPrefix();
    }
    return (expr == nullptr) ? nullptr : static_cast<const hldb::RefObj *>(expr)->getActual();
  }

  // What the root reference of terminal 'index' of a gate is bound to.
  static const hldb::Any *termActual(const hldb::Gate *gate, size_t index) {
    if ((gate == nullptr) || (gate->getPrimTerms() == nullptr) || (index >= gate->getPrimTerms()->size())) {
      return nullptr;
    }
    return rootActual(gate->getPrimTerms()->at(index)->getExpr());
  }

  // Loop generate scheme of 'gf': initialization 'genvar = init', a condition with operator
  // 'condOp' whose first operand is the genvar, and one iteration.
  static void expectScheme(const hldb::GenFor *gf, std::string_view genvar, std::string_view init, int32_t condOp) {
    ASSERT_NE(gf, nullptr) << genvar;
    ASSERT_NE(gf->getForInitStmts(), nullptr) << genvar;
    ASSERT_EQ(gf->getForInitStmts()->size(), 1u) << genvar;
    const hldb::Assignment *const a = any_cast<hldb::Assignment>(gf->getForInitStmts()->at(0));
    ASSERT_NE(a, nullptr) << genvar;
    const hldb::Any *lhs = a->getLhs();
    if ((lhs != nullptr) && (lhs->getAnyType() == hldb::AnyType::RefObj)) {
      lhs = static_cast<const hldb::RefObj *>(lhs)->getActual();
    }
    const hldb::GenVar *const v = any_cast<hldb::GenVar>(lhs);
    ASSERT_NE(v, nullptr) << genvar;
    EXPECT_EQ(v->getName(), genvar);
    const hldb::Constant *const c = a->getRhs<hldb::Constant>();
    ASSERT_NE(c, nullptr) << genvar;
    EXPECT_EQ(c->getDecompile(), init) << genvar;
    const hldb::Operation *const cond = gf->getCondition<hldb::Operation>();
    ASSERT_NE(cond, nullptr) << genvar;
    EXPECT_EQ(cond->getOpType(), condOp) << genvar;
    ASSERT_NE(cond->getOperands(), nullptr) << genvar;
    ASSERT_EQ(cond->getOperands()->size(), 2u) << genvar;
    EXPECT_EQ(rootActual(cond->getOperands()->at(0)), v) << genvar;
    ASSERT_NE(gf->getForIncStmts(), nullptr) << genvar;
    EXPECT_EQ(gf->getForIncStmts()->size(), 1u) << genvar;
  }

  // What the second operand of a loop generate condition is bound to (or the constant itself).
  static const hldb::Any *condBound(const hldb::GenFor *gf) {
    if (gf == nullptr) return nullptr;
    const hldb::Operation *const cond = gf->getCondition<hldb::Operation>();
    if ((cond == nullptr) || (cond->getOperands() == nullptr) || (cond->getOperands()->size() != 2)) return nullptr;
    const hldb::Any *const rhs = cond->getOperands()->at(1);
    return (rhs->getAnyType() == hldb::AnyType::Constant) ? rhs : rootActual(rhs);
  }

  // Parameter 'name' in 'params' with constant default 'value' and the given local-ness.
  template <typename C>
  static void expectParam(const C *params, std::string_view name, std::string_view value, bool local) {
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(name, params);
    ASSERT_NE(p, nullptr) << name;
    EXPECT_EQ(p->getLocalParam(), local) << name;
    const hldb::Constant *const c = p->getExpr<hldb::Constant>();
    ASSERT_NE(c, nullptr) << name;
    EXPECT_EQ(c->getDecompile(), value) << name;
  }

  // Ports of module 'name', in order, with their directions.
  static void expectPorts(std::string_view name, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getPorts(), nullptr) << name;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << name;
    for (size_t k = 0; k < ports.size(); ++k) {
      const hldb::Port *const p = m->getPorts()->at(k);
      EXPECT_EQ(p->getName(), ports[k].first) << name << " port " << k;
      EXPECT_EQ(p->getDirection(), ports[k].second) << name << " port " << ports[k].first;
    }
  }

  static const hldb::GenBlock *getBlock() {
    const hldb::GenFor *const gf = genStmt<hldb::GenFor>("addergen1", 0);
    return (gf == nullptr) ? nullptr : gf->getStmt<hldb::GenBlock>();
  }

  static const hldb::Net *moduleNet(std::string_view name) {
    const hldb::Module *const m = getModule("addergen1");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Net>(name, m->getNets());
  }
};

TEST_F(GenForAdderLocalNetsTest, BlockHoldsFiveGates) {
  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  EXPECT_EQ(blk->getName(), std::string_view("bitnum"));
  const char *const names[] = {"g1", "g2", "g3", "g4", "g5"};
  const int32_t types[] = {vpiXorPrim, vpiXorPrim, vpiAndPrim, vpiAndPrim, vpiOrPrim};
  for (size_t k = 0; k < 5; ++k) {
    const hldb::Gate *const gate = hldb::findByName<hldb::Gate>(names[k], blk->getPrimitives());
    ASSERT_NE(gate, nullptr) << names[k];
    EXPECT_EQ(gate->getPrimType(), types[k]) << names[k];
    ASSERT_NE(gate->getPrimTerms(), nullptr) << names[k];
    EXPECT_EQ(gate->getPrimTerms()->size(), 3u) << names[k];
  }
}

TEST_F(GenForAdderLocalNetsTest, BlockDeclaresThreeNets) {
  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  for (const char *const n : {"t1", "t2", "t3"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(n, blk->getNets());
    ASSERT_NE(net, nullptr) << n << " not found in block bitnum";
    EXPECT_EQ(net->getNetType(), vpiWire) << n;
    EXPECT_EQ(moduleNet(n), nullptr) << n << " belongs to block bitnum, not to the module";
  }
}

TEST_F(GenForAdderLocalNetsTest, GatesConnectToBlockNets) {
  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  const hldb::Net *const t1 = hldb::findByName<hldb::Net>("t1", blk->getNets());
  const hldb::Net *const t2 = hldb::findByName<hldb::Net>("t2", blk->getNets());
  const hldb::Net *const t3 = hldb::findByName<hldb::Net>("t3", blk->getNets());
  ASSERT_NE(t1, nullptr);
  ASSERT_NE(t2, nullptr);
  ASSERT_NE(t3, nullptr);
  const hldb::Gate *const g1 = hldb::findByName<hldb::Gate>("g1", blk->getPrimitives());
  ASSERT_NE(g1, nullptr);
  EXPECT_EQ(termActual(g1, 0), t1);
  EXPECT_EQ(termActual(g1, 1), moduleNet("a"));
  const hldb::Gate *const g2 = hldb::findByName<hldb::Gate>("g2", blk->getPrimitives());
  ASSERT_NE(g2, nullptr);
  EXPECT_EQ(termActual(g2, 0), moduleNet("sum"));
  EXPECT_EQ(termActual(g2, 1), t1);
  const hldb::Gate *const g4 = hldb::findByName<hldb::Gate>("g4", blk->getPrimitives());
  ASSERT_NE(g4, nullptr);
  EXPECT_EQ(termActual(g4, 0), t3);
  const hldb::Gate *const g5 = hldb::findByName<hldb::Gate>("g5", blk->getPrimitives());
  ASSERT_NE(g5, nullptr);
  EXPECT_EQ(termActual(g5, 0), moduleNet("c"));
  EXPECT_EQ(termActual(g5, 1), t2);
  EXPECT_EQ(termActual(g5, 2), t3);
}

TEST_F(GenForAdderLocalNetsTest, PortsParameterAndNets) {
  const hldb::Module *const m = getModule("addergen1");
  ASSERT_NE(m, nullptr);

  expectPorts("addergen1", {{"co", vpiOutput}, {"sum", vpiOutput}, {"a", vpiInput}, {"b", vpiInput}, {"ci", vpiInput}});
  expectParam(m->getParameters(), "SIZE", "4", false);
  EXPECT_NE(moduleNet("c"), nullptr) << "wire [SIZE :0] c";
  EXPECT_NE(hldb::findByName<hldb::GenVar>("i", m->getGenVars()), nullptr) << "genvar i";
}

TEST_F(GenForAdderLocalNetsTest, ContinuousAssignsAndScheme) {
  const hldb::Module *const m = getModule("addergen1");
  ASSERT_NE(m, nullptr);

  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 2u);
  bool sawCarryIn = false;
  bool sawCarryOut = false;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (rootActual(ca->getLhs()) == moduleNet("c")) {
      sawCarryIn = true;
      EXPECT_EQ(rootActual(ca->getRhs()), moduleNet("ci")) << "assign c[0] = ci";
    } else if (rootActual(ca->getLhs()) == moduleNet("co")) {
      sawCarryOut = true;
      EXPECT_EQ(rootActual(ca->getRhs()), moduleNet("c")) << "assign co = c[SIZE]";
    }
  }
  EXPECT_TRUE(sawCarryIn) << "assign c[0] = ci";
  EXPECT_TRUE(sawCarryOut) << "assign co = c[SIZE]";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("addergen1", 0);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(gf), hldb::findByName<hldb::Parameter>("SIZE", m->getParameters()));
}

TEST_F(GenForAdderLocalNetsTest, AllGateTerminals) {
  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  const char *const gates[] = {"g1", "g2", "g3", "g4", "g5"};
  const char *const terms[5][3] = {
      {"t1", "a", "b"}, {"sum", "t1", "c"}, {"t2", "a", "b"}, {"t3", "t1", "c"}, {"c", "t2", "t3"}};
  for (size_t g = 0; g < 5; ++g) {
    const hldb::Gate *const gate = hldb::findByName<hldb::Gate>(gates[g], blk->getPrimitives());
    ASSERT_NE(gate, nullptr) << gates[g];
    for (size_t k = 0; k < 3; ++k) {
      const hldb::Net *const local = hldb::findByName<hldb::Net>(terms[g][k], blk->getNets());
      const hldb::Net *const expected = (local != nullptr) ? local : moduleNet(terms[g][k]);
      ASSERT_NE(expected, nullptr) << terms[g][k];
      EXPECT_EQ(termActual(gate, k), expected) << gates[g] << " terminal " << k;
    }
  }
}

TEST_F(GenForAdderLocalNetsTest, CompilesWithoutErrors) {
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
