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

// IEEE 1800-2023 Sec 27.5: direct nesting applies to "conditional generate constructs nested in
// conditional generate constructs" and "It is permissible to combine if-generate and
// case-generate constructs". The generate block of item 0 of 'case (P)' is a single
// case-generate without begin-end, so its blocks named u belong to the outer construct and may
// share the name of the outer default block u. In module m2, item 0 is a single if-generate,
// also directly nested.
// Source: tests/Google/chapter-27/27.5--gen_case_in_case.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/case_item.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_case.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenCaseInCaseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_case_in_case.hlc"}); }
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

TEST_F(GenCaseInCaseTest, OuterCase) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 34u) << "module m ... endmodule";

  expectParam(m->getParameters(), "P", "0", false);
  expectParam(m->getParameters(), "Q", "1", false);
  const hldb::GenCase *const outer = genStmt<hldb::GenCase>("m", 0);
  ASSERT_NE(outer, nullptr) << "case (P) ... endcase";
  EXPECT_EQ(outer->getStartLine(), 24u) << "case (P) ... endcase";
  EXPECT_EQ(outer->getEndLine(), 33u) << "case (P) ... endcase";

  EXPECT_EQ(rootActual(outer->getCondition()), hldb::findByName<hldb::Parameter>("P", m->getParameters()));
  ASSERT_NE(outer->getCaseItems(), nullptr);
  ASSERT_EQ(outer->getCaseItems()->size(), 2u);
  const hldb::CaseItem *const item0 = outer->getCaseItems()->at(0);
  ASSERT_NE(item0->getExprs(), nullptr);
  ASSERT_EQ(item0->getExprs()->size(), 1u);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(item0->getExprs()->at(0));
    ASSERT_NE(c, nullptr) << "0:";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "0:";
  }

  const hldb::CaseItem *const dflt = outer->getCaseItems()->at(1);
  EXPECT_TRUE((dflt->getExprs() == nullptr) || dflt->getExprs()->empty()) << "default:";
  const hldb::GenBlock *const u = dflt->getStmt<hldb::GenBlock>();
  ASSERT_NE(u, nullptr) << "u";
  EXPECT_EQ((u)->getName(), std::string_view("u"));
  ASSERT_NE(u, nullptr) << "default: begin : u ... end";
  EXPECT_EQ(u->getStartLine(), 30u) << "default: begin : u ... end";
  EXPECT_EQ(u->getEndLine(), 32u) << "default: begin : u ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("c", u->getVariables()), nullptr) << "c";
}

TEST_F(GenCaseInCaseTest, InnerCaseIsDirectlyNested) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenCase *const outer = genStmt<hldb::GenCase>("m", 0);
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getCaseItems(), nullptr);
  ASSERT_FALSE(outer->getCaseItems()->empty());
  const hldb::Any *const body = outer->getCaseItems()->at(0)->getStmt();
  ASSERT_NE(body, nullptr);
  ASSERT_EQ(body->getAnyType(), hldb::AnyType::GenCase) << "27.5: directly nested, no extra scope";
  const hldb::GenCase *const inner = any_cast<hldb::GenCase>(body);
  ASSERT_NE(inner, nullptr) << "case (Q) ... endcase";
  EXPECT_EQ(inner->getStartLine(), 26u) << "case (Q) ... endcase";
  EXPECT_EQ(inner->getEndLine(), 29u) << "case (Q) ... endcase";

  EXPECT_EQ(rootActual(inner->getCondition()), hldb::findByName<hldb::Parameter>("Q", m->getParameters()));
  ASSERT_NE(inner->getCaseItems(), nullptr);
  ASSERT_EQ(inner->getCaseItems()->size(), 2u);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(inner->getCaseItems()->at(0)->getExprs()->at(0));
    ASSERT_NE(c, nullptr) << "0:";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "0:";
  }

  const hldb::GenBlock *const ua = inner->getCaseItems()->at(0)->getStmt<hldb::GenBlock>();
  ASSERT_NE(ua, nullptr) << "u";
  EXPECT_EQ((ua)->getName(), std::string_view("u"));

  EXPECT_EQ(ua->getStartLine(), 27u);
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", ua->getVariables()), nullptr) << "a";

  const hldb::GenBlock *const ub = inner->getCaseItems()->at(1)->getStmt<hldb::GenBlock>();
  ASSERT_NE(ub, nullptr) << "u";
  EXPECT_EQ((ub)->getName(), std::string_view("u"));

  EXPECT_EQ(ub->getStartLine(), 28u);
  EXPECT_NE(hldb::findByName<hldb::Variable>("b", ub->getVariables()), nullptr) << "b";
}

TEST_F(GenCaseInCaseTest, InnerIfIsDirectlyNested) {
  const hldb::Module *const m = getModule("m2");
  ASSERT_NE(m, nullptr) << "module m2";
  const hldb::GenCase *const outer = genStmt<hldb::GenCase>("m2", 0);
  ASSERT_NE(outer, nullptr) << "case (P) ... endcase";
  ASSERT_NE(outer->getCaseItems(), nullptr);
  ASSERT_EQ(outer->getCaseItems()->size(), 2u);
  const hldb::Any *const body = outer->getCaseItems()->at(0)->getStmt();
  ASSERT_NE(body, nullptr);
  ASSERT_EQ(body->getAnyType(), hldb::AnyType::GenIf) << "27.5: directly nested, no extra scope";
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(body);
  EXPECT_EQ(gi->getStartLine(), 39u) << "if (P == 0) begin : v ... end";
  const hldb::Operation *const cond = gi->getCondition<hldb::Operation>();
  ASSERT_NE(cond, nullptr) << "P == 0";
  EXPECT_EQ(cond->getOpType(), vpiEqOp);
  ASSERT_NE(cond->getOperands(), nullptr);
  ASSERT_EQ(cond->getOperands()->size(), 2u);
  EXPECT_EQ(rootActual(cond->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("P", m->getParameters()));
  const hldb::GenBlock *const v = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(v, nullptr) << "v";
  EXPECT_EQ(v->getName(), std::string_view("v"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("d", v->getVariables()), nullptr) << "d";
}

TEST_F(GenCaseInCaseTest, CompilesWithoutErrors) {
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
