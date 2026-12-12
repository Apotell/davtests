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

// IEEE 1800-2023 Sec 27.2: "Parameters declared in generate blocks shall be treated as
// localparams (see 6.20.4)." Generate block g (an if-generate) declares 'parameter int P' and
// 'localparam int Q = P + 1'; loop generate block f declares 'parameter int R'. The module's own
// parameter W, declared in its parameter port list, stays overridable.
// Source: tests/Google/chapter-27/27.2--gen_block_param_localparam.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_var.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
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

class GenBlockParamLocalparamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_block_param_localparam.hlc"}); }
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

TEST_F(GenBlockParamLocalparamTest, IfBlockParameterIsLocalparam) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "'if (W > 1) begin : g' should be the first generate construct";
  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr);
  EXPECT_EQ(g->getName(), std::string_view("g"));
  const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("P", g->getParameters());
  ASSERT_NE(p, nullptr) << "parameter P not found in generate block g";
  EXPECT_TRUE(p->getLocalParam()) << "27.2: a parameter declared in a generate block is a localparam";
}

TEST_F(GenBlockParamLocalparamTest, IfBlockLocalparamUsesP) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr);
  const hldb::Parameter *const q = hldb::findByName<hldb::Parameter>("Q", g->getParameters());
  ASSERT_NE(q, nullptr);
  EXPECT_TRUE(q->getLocalParam());
  const hldb::Operation *const add = q->getExpr<hldb::Operation>();
  ASSERT_NE(add, nullptr) << "Q = P + 1";
  EXPECT_EQ(add->getOpType(), vpiAddOp);
  ASSERT_NE(add->getOperands(), nullptr);
  ASSERT_EQ(add->getOperands()->size(), 2u);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(add->getOperands()->at(0));
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getActual(), hldb::findByName<hldb::Parameter>("P", g->getParameters()));
}

TEST_F(GenBlockParamLocalparamTest, LoopBlockParameterIsLocalparam) {
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 1);
  ASSERT_NE(gf, nullptr) << "the loop generate construct should be the second generate construct";
  const hldb::GenBlock *const f = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(f, nullptr);
  EXPECT_EQ(f->getName(), std::string_view("f"));
  const hldb::Parameter *const r = hldb::findByName<hldb::Parameter>("R", f->getParameters());
  ASSERT_NE(r, nullptr) << "parameter R not found in generate block f";
  EXPECT_TRUE(r->getLocalParam()) << "27.2: a parameter declared in a generate block is a localparam";
}

TEST_F(GenBlockParamLocalparamTest, ModuleParameterStaysOverridable) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  const hldb::Parameter *const w = hldb::findByName<hldb::Parameter>("W", m->getParameters());
  ASSERT_NE(w, nullptr);
  EXPECT_FALSE(w->getLocalParam()) << "6.20.1: a parameter in the parameter port list is overridable";
}

TEST_F(GenBlockParamLocalparamTest, ModuleParameterDefault) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "W", "2", false);
}

TEST_F(GenBlockParamLocalparamTest, IfConditionComparesW) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const gt = gi->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr) << "W > 1";
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  ASSERT_NE(gt->getOperands(), nullptr);
  ASSERT_EQ(gt->getOperands()->size(), 2u);
  EXPECT_EQ(rootActual(gt->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("W", m->getParameters()));
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gt->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "1";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "1";
  }
}

TEST_F(GenBlockParamLocalparamTest, BlockParameterValues) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr);
  expectParam(gi->getStmt<hldb::GenBlock>()->getParameters(), "P", "4", true);
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 1);
  ASSERT_NE(gf, nullptr);
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr);
  expectParam(gf->getStmt<hldb::GenBlock>()->getParameters(), "R", "7", true);
}

TEST_F(GenBlockParamLocalparamTest, LoopSchemeUsesW) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 1);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(gf), hldb::findByName<hldb::Parameter>("W", m->getParameters()));
  ASSERT_NE(gf->getForIncStmts(), nullptr);
  ASSERT_EQ(gf->getForIncStmts()->size(), 1u);
  const hldb::Operation *const inc = any_cast<hldb::Operation>(gf->getForIncStmts()->at(0));
  ASSERT_NE(inc, nullptr) << "i++";
  EXPECT_EQ(inc->getOpType(), vpiPostIncOp);
}

TEST_F(GenBlockParamLocalparamTest, CompilesWithoutErrors) {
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
