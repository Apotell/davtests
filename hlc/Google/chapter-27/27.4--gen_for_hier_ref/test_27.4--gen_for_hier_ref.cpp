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

// IEEE 1800-2023 Sec 27.4: "If the generate block is named, it is a declaration of an array of
// generate block instances. The index values in this array are the values assumed by the genvar
// during elaboration. This can be a sparse array". Sec 27.3: "Names in instantiated named
// generate blocks can be referenced hierarchically as described in 23.6." Genvar i takes 0, 2
// and 4; line 29 reads 'blk[4].v', variable v of block blk.
// Source: tests/Google/chapter-27/27.4--gen_for_hier_ref.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenForHierRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_hier_ref.hlc"}); }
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

  // What the second operand of a loop generate condition is bound to (or the constant itself).
  static const hldb::Any *condBound(const hldb::GenFor *gf) {
    if (gf == nullptr) return nullptr;
    const hldb::Operation *const cond = gf->getCondition<hldb::Operation>();
    if ((cond == nullptr) || (cond->getOperands() == nullptr) || (cond->getOperands()->size() != 2)) return nullptr;
    const hldb::Any *const rhs = cond->getOperands()->at(1);
    return (rhs->getAnyType() == hldb::AnyType::Constant) ? rhs : rootActual(rhs);
  }
};

TEST_F(GenForHierRefTest, HierarchicalNameBindsToBlockVariable) {
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenBlock *const blk = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(blk, nullptr);
  EXPECT_EQ(blk->getName(), std::string_view("blk"));
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("v", blk->getVariables());
  ASSERT_NE(v, nullptr);
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  const hldb::RefObj *const path = m->getContAssigns()->at(0)->getRhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr) << "blk[4].v";
  EXPECT_EQ(path->getActual(), v);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  const hldb::BitSelect *const sel = any_cast<hldb::BitSelect>(path->getPathElems()->at(0));
  ASSERT_NE(sel, nullptr) << "blk[4]";
  EXPECT_EQ(rootActual(sel), blk);
  const hldb::Constant *const four = sel->getIndex<hldb::Constant>();
  ASSERT_NE(four, nullptr);
  EXPECT_EQ(four->getDecompile(), std::string_view("4"));
}

TEST_F(GenForHierRefTest, SchemeAndAssignedVariable) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  EXPECT_NE(hldb::findByName<hldb::Variable>("i", m->getVariables()), nullptr) << "genvar i";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "i < 6";
    EXPECT_EQ(c->getDecompile(), std::string_view("6")) << "i < 6";
  }

  const hldb::Assignment *const inc = any_cast<hldb::Assignment>(gf->getForIncStmts()->at(0));
  ASSERT_NE(inc, nullptr);
  const hldb::Operation *const add = inc->getRhs<hldb::Operation>();
  ASSERT_NE(add, nullptr) << "i + 2";
  EXPECT_EQ(add->getOpType(), vpiAddOp);
  ASSERT_NE(add->getOperands(), nullptr);
  ASSERT_EQ(add->getOperands()->size(), 2u);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(add->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "+ 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "+ 2";
  }

  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  EXPECT_EQ(rootActual(m->getContAssigns()->at(0)->getLhs()), hldb::findByName<hldb::Variable>("x", m->getVariables()));
}

TEST_F(GenForHierRefTest, VariableXDeclared) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  EXPECT_NE(hldb::findByName<hldb::Variable>("x", m->getVariables()), nullptr) << "logic x";
}

TEST_F(GenForHierRefTest, CompilesWithoutErrors) {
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
