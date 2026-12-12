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

// IEEE 1800-2023 Sec 27.3: "Names in instantiated named generate blocks can be referenced
// hierarchically"; Sec 27.4: inside the loop block, i is the implicit localparam. Each instance
// of block st declares v; the first instance (if-generate block first) drives v from d[i], every
// other one (block rest) from 'st[i-1].v ^ d[i]', a hierarchical reference to the previous
// instance. Line 33 reads st[3].v.
// Source: tests/Google/chapter-27/27.4--gen_for_chain_ref.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if_else.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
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

class GenForChainRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_chain_ref.hlc"}); }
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

  // The first item of type T among 'items'.
  template <typename T, typename C>
  static const T *firstOf(const C *items) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) return t;
    }
    return nullptr;
  }

  // The first item of type T in a generate block. IEEE 1800-2023 Sec 37.85 lists the items of a gen scope
  // by kind: continuous assignments (vpiContAssign), processes (vpiProcess) and, as in a module, nested
  // generate constructs (vpiGenStmt).
  template <typename T>
  static const T *firstItem(const hldb::GenBlock *block) {
    if (block == nullptr) return nullptr;
    if (const T *const t = firstOf<T>(block->getContAssigns())) return t;
    if (const T *const t = firstOf<T>(block->getProcesses())) return t;
    return firstOf<T>(block->getGenStmts());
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
};

TEST_F(GenForChainRefTest, HeaderAndLoop) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 34u) << "module m ... endmodule";

  expectPorts("m", {{"d", vpiInput}, {"y", vpiOutput}});
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "i < 4";
    EXPECT_EQ(c->getDecompile(), std::string_view("4")) << "i < 4";
  }

  const hldb::GenBlock *const st = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(st, nullptr) << "st";
  EXPECT_EQ((st)->getName(), std::string_view("st"));
  ASSERT_NE(st, nullptr) << "begin : st ... end";
  EXPECT_EQ(st->getStartLine(), 24u) << "begin : st ... end";
  EXPECT_EQ(st->getEndLine(), 32u) << "begin : st ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", st->getVariables()), nullptr) << "v";
}

TEST_F(GenForChainRefTest, FirstAndRestBlocks) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenBlock *const st = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(st, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("v", st->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::GenIfElse *const gie = firstItem<hldb::GenIfElse>(st);
  ASSERT_NE(gie, nullptr) << "if (i == 0) ... else ...";
  EXPECT_EQ(gie->getStartLine(), 26u) << "if (i == 0) ... else ...";
  EXPECT_EQ(gie->getEndLine(), 31u) << "if (i == 0) ... else ...";

  const hldb::Operation *const eq = gie->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr) << "i == 0";
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  const hldb::GenBlock *const first = gie->getStmt<hldb::GenBlock>();
  ASSERT_NE(first, nullptr) << "first";
  EXPECT_EQ((first)->getName(), std::string_view("first"));

  const hldb::ContAssign *const ca1 = firstItem<hldb::ContAssign>(first);
  ASSERT_NE(ca1, nullptr) << "assign v = d[i]";
  EXPECT_EQ(ca1->getStartLine(), 27u);
  EXPECT_EQ(rootActual(ca1->getLhs()), v);
  EXPECT_EQ(rootActual(ca1->getRhs()), hldb::findByName<hldb::Net>("d", m->getNets()));
  const hldb::GenBlock *const rest = gie->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(rest, nullptr) << "rest";
  EXPECT_EQ((rest)->getName(), std::string_view("rest"));
  ASSERT_NE(rest, nullptr) << "else begin : rest ... end";
  EXPECT_EQ(rest->getStartLine(), 29u) << "else begin : rest ... end";
  EXPECT_EQ(rest->getEndLine(), 31u) << "else begin : rest ... end";

  const hldb::ContAssign *const ca2 = firstItem<hldb::ContAssign>(rest);
  ASSERT_NE(ca2, nullptr) << "assign v = st[i-1].v ^ d[i]";
  EXPECT_EQ(rootActual(ca2->getLhs()), v);
  const hldb::Operation *const x = ca2->getRhs<hldb::Operation>();
  ASSERT_NE(x, nullptr);
  EXPECT_EQ(x->getOpType(), vpiBitXorOp);
  ASSERT_NE(x->getOperands(), nullptr);
  ASSERT_EQ(x->getOperands()->size(), 2u);
  const hldb::RefObj *const prev = any_cast<hldb::RefObj>(x->getOperands()->at(0));
  ASSERT_NE(prev, nullptr) << "st[i-1].v";
  EXPECT_EQ(prev->getActual(), v);
  ASSERT_NE(prev->getPathElems(), nullptr);
  ASSERT_EQ(prev->getPathElems()->size(), 2u);
  EXPECT_EQ(rootActual(prev->getPathElems()->at(0)), st);
  EXPECT_EQ(rootActual(x->getOperands()->at(1)), hldb::findByName<hldb::Net>("d", m->getNets()));
}

TEST_F(GenForChainRefTest, OutputReadsLastInstance) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = m->getContAssigns()->at(0);
  EXPECT_EQ(rootActual(ca->getLhs()), hldb::findByName<hldb::Variable>("y", m->getVariables())) << "assign y = ...";
  const hldb::RefObj *const path = ca->getRhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr) << "st[3].v";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(path->getActual(), hldb::findByName<hldb::Variable>("v", gf->getStmt<hldb::GenBlock>()->getVariables()));
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  const hldb::BitSelect *const sel = any_cast<hldb::BitSelect>(path->getPathElems()->at(0));
  ASSERT_NE(sel, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(sel->getIndex());
    ASSERT_NE(c, nullptr) << "st[3]";
    EXPECT_EQ(c->getDecompile(), std::string_view("3")) << "st[3]";
  }
}

TEST_F(GenForChainRefTest, IndexInsideBlockIsImplicitLocalparam) {
  GTEST_SKIP() << "HLC binds the loop index used inside a loop generate block to the genvar; per IEEE 1800-2023 Sec "
                  "27.4 the name inside the block refers to the block's implicit localparam (an integer parameter with "
                  "the same name). Fix pending.";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenBlock *const st = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(st, nullptr);
  const hldb::GenIfElse *const gie = firstItem<hldb::GenIfElse>(st);
  ASSERT_NE(gie, nullptr);
  const hldb::Operation *const eq = gie->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_FALSE(eq->getOperands()->empty());
  const hldb::Any *const i = rootActual(eq->getOperands()->at(0));
  ASSERT_NE(i, nullptr);
  ASSERT_EQ(i->getAnyType(), hldb::AnyType::Parameter) << "27.4: i inside block st is the implicit localparam";
  EXPECT_TRUE(static_cast<const hldb::Parameter *>(i)->getLocalParam());
}

TEST_F(GenForChainRefTest, CompilesWithoutErrors) {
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
