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

// IEEE 1800-2023 Sec 27.5: "If the generate block selected for instantiation is named, then this
// name declares a generate block instance and is the name for the scope it creates. Normal rules
// for hierarchical naming apply." Both alternatives are named impl and declare r, so 'impl.r'
// (line 31) names r of whichever block is selected: the then-block when FAST is 1.
// Source: tests/Google/chapter-27/27.5--gen_cond_hier_ref.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenCondHierRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_cond_hier_ref.hlc"}); }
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

TEST_F(GenCondHierRefTest, Alternatives) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 32u) << "module m ... endmodule";

  expectParam(m->getParameters(), "FAST", "1", false);
  const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("m", 0);
  ASSERT_NE(gie, nullptr) << "if (FAST) ... else ...";
  EXPECT_EQ(gie->getStartLine(), 24u) << "if (FAST) ... else ...";
  EXPECT_EQ(gie->getEndLine(), 29u) << "if (FAST) ... else ...";

  EXPECT_EQ(rootActual(gie->getCondition()), hldb::findByName<hldb::Parameter>("FAST", m->getParameters()));
  ASSERT_NE(gie->getStmt<hldb::GenBlock>(), nullptr) << "impl";
  EXPECT_EQ((gie->getStmt<hldb::GenBlock>())->getName(), std::string_view("impl"));
  ASSERT_NE(gie->getStmt<hldb::GenBlock>(), nullptr) << "begin : impl";
  EXPECT_EQ(gie->getStmt<hldb::GenBlock>()->getStartLine(), 24u) << "begin : impl";
  EXPECT_EQ(gie->getStmt<hldb::GenBlock>()->getEndLine(), 26u) << "begin : impl";
  EXPECT_NE(hldb::findByName<hldb::Variable>("r", gie->getStmt<hldb::GenBlock>()->getVariables()), nullptr) << "r";
  ASSERT_NE(gie->getElseStmt<hldb::GenBlock>(), nullptr) << "impl";
  EXPECT_EQ((gie->getElseStmt<hldb::GenBlock>())->getName(), std::string_view("impl"));
  ASSERT_NE(gie->getElseStmt<hldb::GenBlock>(), nullptr) << "else begin : impl";
  EXPECT_EQ(gie->getElseStmt<hldb::GenBlock>()->getStartLine(), 27u) << "else begin : impl";
  EXPECT_EQ(gie->getElseStmt<hldb::GenBlock>()->getEndLine(), 29u) << "else begin : impl";
  EXPECT_NE(hldb::findByName<hldb::Variable>("r", gie->getElseStmt<hldb::GenBlock>()->getVariables()), nullptr) << "r";
}

TEST_F(GenCondHierRefTest, ReferenceBindsToAnAlternative) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("m", 0);
  ASSERT_NE(gie, nullptr);
  ASSERT_NE(gie->getStmt<hldb::GenBlock>(), nullptr);
  ASSERT_NE(gie->getElseStmt<hldb::GenBlock>(), nullptr);
  const hldb::Variable *const r1 =
      hldb::findByName<hldb::Variable>("r", gie->getStmt<hldb::GenBlock>()->getVariables());
  const hldb::Variable *const r2 =
      hldb::findByName<hldb::Variable>("r", gie->getElseStmt<hldb::GenBlock>()->getVariables());
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", m->getVariables());
  ASSERT_NE(x, nullptr) << "logic x";
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  EXPECT_EQ(rootActual(m->getContAssigns()->at(0)->getLhs()), x);
  const hldb::RefObj *const path = m->getContAssigns()->at(0)->getRhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr) << "impl.r";
  ASSERT_NE(path->getActual(), nullptr);
  EXPECT_TRUE((path->getActual() == r1) || (path->getActual() == r2)) << "impl.r names r of block impl";
  if (m_design->getElaborated()) EXPECT_EQ(path->getActual(), r1) << "FAST is 1: the then-block is selected";
}

TEST_F(GenCondHierRefTest, CompilesWithoutErrors) {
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
