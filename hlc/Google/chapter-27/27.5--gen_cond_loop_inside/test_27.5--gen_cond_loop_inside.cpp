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

// IEEE 1800-2023 Sec 27.5: alternatives of one conditional generate construct may share a name
// (g). Each holds a loop generate construct whose block is named s; Sec 27.2 allows "other
// generate constructs" in a generate block. The then-block counts up from 0, the else-block down
// from N.
// Source: tests/Google/chapter-27/27.5--gen_cond_loop_inside.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_var.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenCondLoopInsideTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_cond_loop_inside.hlc"}); }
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
};

TEST_F(GenCondLoopInsideTest, Header) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 34u) << "module m ... endmodule";

  expectParam(m->getParameters(), "N", "2", false);
  expectParam(m->getParameters(), "UP", "1", false);
  const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("m", 0);
  ASSERT_NE(gie, nullptr);
  EXPECT_EQ(rootActual(gie->getCondition()), hldb::findByName<hldb::Parameter>("UP", m->getParameters()));
}

TEST_F(GenCondLoopInsideTest, UpBlock) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("m", 0);
  ASSERT_NE(gie, nullptr);
  const hldb::GenBlock *const g = gie->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr) << "g";
  EXPECT_EQ((g)->getName(), std::string_view("g"));
  ASSERT_NE(g, nullptr) << "begin : g ... end";
  EXPECT_EQ(g->getStartLine(), 24u) << "begin : g ... end";
  EXPECT_EQ(g->getEndLine(), 28u) << "begin : g ... end";

  const hldb::GenFor *const gf = firstItem<hldb::GenFor>(g);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(gf), hldb::findByName<hldb::Parameter>("N", m->getParameters()));
  const hldb::Operation *const inc = any_cast<hldb::Operation>(gf->getForIncStmts()->at(0));
  ASSERT_NE(inc, nullptr);
  EXPECT_EQ(inc->getOpType(), vpiPostIncOp);
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr) << "s";
  EXPECT_EQ((gf->getStmt<hldb::GenBlock>())->getName(), std::string_view("s"));
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr) << "begin : s";
  EXPECT_EQ(gf->getStmt<hldb::GenBlock>()->getStartLine(), 25u) << "begin : s";
  EXPECT_EQ(gf->getStmt<hldb::GenBlock>()->getEndLine(), 27u) << "begin : s";
  EXPECT_NE(hldb::findByName<hldb::Variable>("u", gf->getStmt<hldb::GenBlock>()->getVariables()), nullptr) << "u";
}

TEST_F(GenCondLoopInsideTest, DownBlock) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("m", 0);
  ASSERT_NE(gie, nullptr);
  const hldb::GenBlock *const g = gie->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr) << "g";
  EXPECT_EQ((g)->getName(), std::string_view("g"));
  ASSERT_NE(g, nullptr) << "else begin : g ... end";
  EXPECT_EQ(g->getStartLine(), 29u) << "else begin : g ... end";
  EXPECT_EQ(g->getEndLine(), 33u) << "else begin : g ... end";

  const hldb::GenFor *const gf = firstItem<hldb::GenFor>(g);
  ASSERT_NE(gf, nullptr);
  ASSERT_NE(gf->getForInitStmts(), nullptr);
  ASSERT_EQ(gf->getForInitStmts()->size(), 1u);
  const hldb::Assignment *const init = any_cast<hldb::Assignment>(gf->getForInitStmts()->at(0));
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(rootActual(init->getRhs()), hldb::findByName<hldb::Parameter>("N", m->getParameters())) << "i = N";
  const hldb::Operation *const gt = gf->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr);
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "i > 0";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "i > 0";
  }

  const hldb::Operation *const dec = any_cast<hldb::Operation>(gf->getForIncStmts()->at(0));
  ASSERT_NE(dec, nullptr);
  EXPECT_EQ(dec->getOpType(), vpiPostDecOp);
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr) << "s";
  EXPECT_EQ((gf->getStmt<hldb::GenBlock>())->getName(), std::string_view("s"));
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr) << "begin : s";
  EXPECT_EQ(gf->getStmt<hldb::GenBlock>()->getStartLine(), 30u) << "begin : s";
  EXPECT_EQ(gf->getStmt<hldb::GenBlock>()->getEndLine(), 32u) << "begin : s";
  EXPECT_NE(hldb::findByName<hldb::Variable>("d", gf->getStmt<hldb::GenBlock>()->getVariables()), nullptr) << "d";
}

TEST_F(GenCondLoopInsideTest, CompilesWithoutErrors) {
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
