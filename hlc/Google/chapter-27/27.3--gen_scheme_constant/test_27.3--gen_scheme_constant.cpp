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

// IEEE 1800-2023 Sec 27.3: "all expressions in generate schemes shall be constant expressions,
// deterministic at elaboration time." The if-generate condition calls the constant function half
// (Sec 11.2.1 allows constant function calls in constant expressions) on parameter W, and the
// loop bound is localparam N.
// Source: tests/Google/chapter-27/27.3--gen_scheme_constant.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/return_stmt.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenSchemeConstantTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_scheme_constant.hlc"}); }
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
    const hldb::Variable *const v = any_cast<hldb::Variable>(lhs);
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

TEST_F(GenSchemeConstantTest, IfConditionCallsConstantFunction) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const eq = gi->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr) << "half(W) == 4";
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(eq->getOperands()->at(0));
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("half", m->getTaskFuncs()));
  ASSERT_NE(call->getArguments(), nullptr);
  EXPECT_EQ(call->getArguments()->size(), 1u);
}

TEST_F(GenSchemeConstantTest, LoopBoundIsLocalparam) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 1);
  ASSERT_NE(gf, nullptr);
  const hldb::Operation *const lt = gf->getCondition<hldb::Operation>();
  ASSERT_NE(lt, nullptr) << "i < N";
  EXPECT_EQ(lt->getOpType(), vpiLtOp);
  ASSERT_NE(lt->getOperands(), nullptr);
  ASSERT_EQ(lt->getOperands()->size(), 2u);
  const hldb::RefObj *const n = any_cast<hldb::RefObj>(lt->getOperands()->at(1));
  ASSERT_NE(n, nullptr);
  const hldb::Parameter *const decl = hldb::findByName<hldb::Parameter>("N", m->getParameters());
  ASSERT_NE(decl, nullptr);
  EXPECT_EQ(n->getActual(), decl);
  EXPECT_TRUE(decl->getLocalParam());
}

TEST_F(GenSchemeConstantTest, ParameterAndFunctionHalf) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "W", "8", false);
  const hldb::Function *const half = hldb::findByName<hldb::Function>("half", m->getTaskFuncs());
  ASSERT_NE(half, nullptr);
  EXPECT_TRUE(half->getAutomatic());
  const hldb::ReturnStmt *const ret = half->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "return x / 2;";
  const hldb::Operation *const div = ret->getCondition<hldb::Operation>();
  ASSERT_NE(div, nullptr);
  EXPECT_EQ(div->getOpType(), vpiDivOp);
}

TEST_F(GenSchemeConstantTest, LocalparamNCallsHalf) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", m->getParameters());
  ASSERT_NE(n, nullptr);
  const hldb::FuncCall *const call = n->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "N = half(W)";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("half", m->getTaskFuncs()));
}

TEST_F(GenSchemeConstantTest, ComparedValueAndBlocks) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const eq = gi->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(eq->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "== 4";
    EXPECT_EQ(c->getDecompile(), std::string_view("4")) << "== 4";
  }

  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr);
  EXPECT_EQ(g->getName(), std::string_view("g"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", g->getVariables()), nullptr) << "a";

  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 1);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  const hldb::GenBlock *const f = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(f, nullptr);
  EXPECT_EQ(f->getName(), std::string_view("f"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("b", f->getVariables()), nullptr) << "b";
}

TEST_F(GenSchemeConstantTest, CompilesWithoutErrors) {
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
