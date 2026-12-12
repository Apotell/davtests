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

// IEEE 1800-2023 Sec 27.6: each generate construct in a scope is numbered in textual order, and
// its unnamed blocks are named genblk<n>. Module top has three constructs: an if (genblk1,
// holding a), a case whose three unnamed blocks (holding b, c and d) are all genblk2, and an if
// (genblk3, holding e). The names belong to the elaborated generate block instances.
// Source: tests/Google/chapter-27/27.6--gen_external_names_case.sv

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

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenExternalNamesCaseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.6--gen_external_names_case.hlc"}); }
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

  static constexpr const char *kElab =
      "HLC builds the definition model only (no elaborated hierarchy); this check needs the elaborated model.";

  // An unnamed generate block holding variable 'var'.
  static void expectUnnamed(const hldb::GenBlock *block, std::string_view var) {
    ASSERT_NE(block, nullptr) << var;
    EXPECT_TRUE(block->getImplicitDecl()) << var;
    EXPECT_NE(hldb::findByName<hldb::Variable>(var, block->getVariables()), nullptr) << var;
  }
};

TEST_F(GenExternalNamesCaseTest, Constructs) {
  const hldb::Module *const m = getModule("top");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module top ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module top ... endmodule";
  EXPECT_EQ(m->getEndLine(), 31u) << "module top ... endmodule";

  expectParam(m->getParameters(), "K", "1", false);
  ASSERT_NE(m->getGenStmts(), nullptr);
  ASSERT_EQ(m->getGenStmts()->size(), 3u);
  const hldb::Parameter *const k = hldb::findByName<hldb::Parameter>("K", m->getParameters());
  const hldb::GenIf *const first = genStmt<hldb::GenIf>("top", 0);
  ASSERT_NE(first, nullptr) << "if (K == 0) logic a;";
  EXPECT_EQ(first->getStartLine(), 24u) << "if (K == 0) logic a;";
  EXPECT_EQ(first->getEndLine(), 24u) << "if (K == 0) logic a;";

  expectUnnamed(first->getStmt<hldb::GenBlock>(), "a");
  const hldb::GenCase *const gc = genStmt<hldb::GenCase>("top", 1);
  ASSERT_NE(gc, nullptr) << "case (K) ... endcase";
  EXPECT_EQ(gc->getStartLine(), 25u) << "case (K) ... endcase";
  EXPECT_EQ(gc->getEndLine(), 29u) << "case (K) ... endcase";

  EXPECT_EQ(rootActual(gc->getCondition()), k);
  ASSERT_NE(gc->getCaseItems(), nullptr);
  ASSERT_EQ(gc->getCaseItems()->size(), 3u);
  const char *const vars[] = {"b", "c", "d"};
  for (size_t i = 0; i < 3; ++i) {
    const hldb::CaseItem *const item = gc->getCaseItems()->at(i);
    EXPECT_EQ(item->getStartLine(), 26u + i);
    expectUnnamed(item->getStmt<hldb::GenBlock>(), vars[i]);
  }
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gc->getCaseItems()->at(0)->getExprs()->at(0));
    ASSERT_NE(c, nullptr) << "0:";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "0:";
  }
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gc->getCaseItems()->at(1)->getExprs()->at(0));
    ASSERT_NE(c, nullptr) << "1:";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "1:";
  }

  const hldb::GenIf *const last = genStmt<hldb::GenIf>("top", 2);
  ASSERT_NE(last, nullptr) << "if (K == 1) logic e;";
  EXPECT_EQ(last->getStartLine(), 30u) << "if (K == 1) logic e;";
  EXPECT_EQ(last->getEndLine(), 30u) << "if (K == 1) logic e;";

  expectUnnamed(last->getStmt<hldb::GenBlock>(), "e");
  for (const hldb::GenIf *const gi : {first, last}) {
    const hldb::Operation *const eq = gi->getCondition<hldb::Operation>();
    ASSERT_NE(eq, nullptr);
    ASSERT_NE(eq->getOperands(), nullptr);
    ASSERT_EQ(eq->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(eq->getOperands()->at(0)), k);
  }
  {
    const hldb::Constant *const c =
        any_cast<hldb::Constant>(first->getCondition<hldb::Operation>()->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "K == 0";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "K == 0";
  }
  {
    const hldb::Constant *const c =
        any_cast<hldb::Constant>(last->getCondition<hldb::Operation>()->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "K == 1";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "K == 1";
  }
}

TEST_F(GenExternalNamesCaseTest, ExternalNames) {
  if (!m_design->getElaborated()) GTEST_SKIP() << "Sec 27.6 names the generate block instances. " << kElab;
  const hldb::GenIf *const first = genStmt<hldb::GenIf>("top", 0);
  const hldb::GenCase *const gc = genStmt<hldb::GenCase>("top", 1);
  const hldb::GenIf *const last = genStmt<hldb::GenIf>("top", 2);
  ASSERT_NE(first, nullptr);
  ASSERT_NE(gc, nullptr);
  ASSERT_NE(last, nullptr);
  ASSERT_NE(first->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(first->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk1"));
  ASSERT_NE(gc->getCaseItems(), nullptr);
  for (const hldb::CaseItem *const item : *gc->getCaseItems()) {
    ASSERT_NE(item->getStmt<hldb::GenBlock>(), nullptr);
    EXPECT_EQ(item->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk2"));
  }
  ASSERT_NE(last->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(last->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk3"));
}

TEST_F(GenExternalNamesCaseTest, CompilesWithoutErrors) {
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
