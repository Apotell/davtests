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

// IEEE 1800-2023 Sec 27.3: expressions in generate schemes shall be constant expressions; Sec
// 11.2.1 allows constant system function calls such as $clog2 (20.8.1) and $bits (20.6.2) in
// them. The if-generate tests $clog2(DEPTH) == 3 and the loop runs to $bits(bus).
// Source: tests/Google/chapter-27/27.3--gen_scheme_sysfunc.sv

#include <hlc/Common/Session.h>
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
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenSchemeSysfuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_scheme_sysfunc.hlc"}); }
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

TEST_F(GenSchemeSysfuncTest, Declarations) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 31u) << "module m ... endmodule";

  expectParam(m->getParameters(), "DEPTH", "8", false);
  EXPECT_NE(hldb::findByName<hldb::Variable>("bus", m->getVariables()), nullptr) << "logic [5:0] bus";
}

TEST_F(GenSchemeSysfuncTest, IfConditionCallsClog2) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if ($clog2(DEPTH) == 3) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 25u) << "if ($clog2(DEPTH) == 3) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 27u) << "if ($clog2(DEPTH) == 3) begin : g ... end";

  const hldb::Operation *const eq = gi->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr);
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  const hldb::SysFuncCall *const clog2 = any_cast<hldb::SysFuncCall>(eq->getOperands()->at(0));
  ASSERT_NE(clog2, nullptr);
  EXPECT_EQ(clog2->getName(), std::string_view("$clog2"));
  ASSERT_NE(clog2->getArguments(), nullptr);
  ASSERT_EQ(clog2->getArguments()->size(), 1u);
  EXPECT_EQ(rootActual(clog2->getArguments()->at(0)->getHighConn()),
            hldb::findByName<hldb::Parameter>("DEPTH", m->getParameters()));
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(eq->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "== 3";
    EXPECT_EQ(c->getDecompile(), std::string_view("3")) << "== 3";
  }
  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr) << "g";
  EXPECT_EQ((gi->getStmt<hldb::GenBlock>())->getName(), std::string_view("g"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", gi->getStmt<hldb::GenBlock>()->getVariables()), nullptr) << "a";
}

TEST_F(GenSchemeSysfuncTest, LoopBoundCallsBits) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 1);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(gf->getStartLine(), 28u);
  const hldb::Operation *const lt = gf->getCondition<hldb::Operation>();
  const hldb::SysFuncCall *const bits = any_cast<hldb::SysFuncCall>(lt->getOperands()->at(1));
  ASSERT_NE(bits, nullptr);
  EXPECT_EQ(bits->getName(), std::string_view("$bits"));
  ASSERT_NE(bits->getArguments(), nullptr);
  ASSERT_EQ(bits->getArguments()->size(), 1u);
  EXPECT_EQ(rootActual(bits->getArguments()->at(0)->getHighConn()),
            hldb::findByName<hldb::Variable>("bus", m->getVariables()));
  const hldb::GenBlock *const f = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(f, nullptr) << "f";
  EXPECT_EQ((f)->getName(), std::string_view("f"));
  ASSERT_NE(f, nullptr) << "begin : f ... end";
  EXPECT_EQ(f->getStartLine(), 28u) << "begin : f ... end";
  EXPECT_EQ(f->getEndLine(), 30u) << "begin : f ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("b", f->getVariables()), nullptr) << "b";
}

TEST_F(GenSchemeSysfuncTest, CompilesWithoutErrors) {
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
