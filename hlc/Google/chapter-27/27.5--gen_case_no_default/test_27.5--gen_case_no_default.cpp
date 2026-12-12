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

// IEEE 1800-2023 Sec 27.5: a case-generate selects "at most one generate block"; Syntax 27-1:
// case_generate_item ::= constant_expression { , constant_expression } : generate_block |
// default ..., so a default item is optional and an item may list several expressions.
// Source: tests/Google/chapter-27/27.5--gen_case_no_default.sv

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
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenCaseNoDefaultTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_case_no_default.hlc"}); }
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

TEST_F(GenCaseNoDefaultTest, CaseItems) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 32u) << "module m ... endmodule";

  expectParam(m->getParameters(), "SEL", "5", false);
  const hldb::GenCase *const gc = genStmt<hldb::GenCase>("m", 0);
  ASSERT_NE(gc, nullptr) << "case (SEL) ... endcase";
  EXPECT_EQ(gc->getStartLine(), 24u) << "case (SEL) ... endcase";
  EXPECT_EQ(gc->getEndLine(), 31u) << "case (SEL) ... endcase";

  EXPECT_EQ(rootActual(gc->getCondition()), hldb::findByName<hldb::Parameter>("SEL", m->getParameters()));
  ASSERT_NE(gc->getCaseItems(), nullptr);
  ASSERT_EQ(gc->getCaseItems()->size(), 2u) << "no default item";
  const std::vector<std::vector<std::string_view>> values = {{"1", "3", "5"}, {"2", "4"}};
  const char *const blocks[] = {"odd", "even"};
  const char *const vars[] = {"o", "e"};
  const uint32_t starts[] = {25, 28};
  for (size_t k = 0; k < 2; ++k) {
    const hldb::CaseItem *const item = gc->getCaseItems()->at(k);
    ASSERT_NE(item->getExprs(), nullptr) << k;
    ASSERT_EQ(item->getExprs()->size(), values[k].size()) << k;
    for (size_t e = 0; e < values[k].size(); ++e) {
      const hldb::Constant *const c = any_cast<hldb::Constant>(item->getExprs()->at(e));
      ASSERT_NE(c, nullptr) << k << "/" << e;
      EXPECT_EQ(c->getDecompile(), values[k][e]);
    }
    const hldb::GenBlock *const blk = item->getStmt<hldb::GenBlock>();
    ASSERT_NE(blk, nullptr) << k;
    EXPECT_EQ(blk->getName(), std::string_view(blocks[k]));
    EXPECT_EQ(blk->getStartLine(), starts[k]);
    EXPECT_EQ(blk->getEndLine(), starts[k] + 2);
    EXPECT_NE(hldb::findByName<hldb::Variable>(vars[k], blk->getVariables()), nullptr) << vars[k];
  }
}

TEST_F(GenCaseNoDefaultTest, CompilesWithoutErrors) {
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
