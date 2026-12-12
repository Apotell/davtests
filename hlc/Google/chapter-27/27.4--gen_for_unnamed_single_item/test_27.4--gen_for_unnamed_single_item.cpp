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

// IEEE 1800-2023 Sec 27.4: generate blocks in loop generate constructs "can consist of only one
// item, which need not be surrounded by begin-end keywords. Even if the begin-end keywords are
// absent, it is still a generate block, which, like all generate blocks, comprises a separate
// scope". Sec 27.6: an unnamed generate block is given the name genblk<n>, n being the number of
// its generate construct in the scope (here 1).
// Source: tests/Google/chapter-27/27.4--gen_for_unnamed_single_item.sv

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
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenForUnnamedSingleItemTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_unnamed_single_item.hlc"}); }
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

  static constexpr const char *kElab =
      "HLC builds the definition model only (no elaborated hierarchy); this check needs the elaborated model.";
};

TEST_F(GenForUnnamedSingleItemTest, SingleItemIsAGenerateBlock) {
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  ASSERT_NE(gf->getStmt(), nullptr);
  ASSERT_EQ(gf->getStmt()->getAnyType(), hldb::AnyType::GenBlock) << "27.4: the single item is still a generate block";
  const hldb::GenBlock *const blk = gf->getStmt<hldb::GenBlock>();
  EXPECT_TRUE(blk->getImplicitDecl()) << "the block has no name in the source";
  const hldb::ContAssign *const ca = firstItem<hldb::ContAssign>(blk);
  ASSERT_NE(ca, nullptr);
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(rootActual(ca->getLhs()), hldb::findByName<hldb::Variable>("w", m->getVariables()));
}

TEST_F(GenForUnnamedSingleItemTest, BlockExternalNameIsGenblk1) {
  if (!m_design->getElaborated()) GTEST_SKIP() << "Sec 27.6 names the generate block instances. " << kElab;
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenBlock *const blk = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(blk, nullptr);
  EXPECT_EQ(blk->getName(), std::string_view("genblk1"));
}

TEST_F(GenForUnnamedSingleItemTest, SchemeAndValue) {
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "i < 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "i < 2";
  }

  const hldb::ContAssign *const ca = firstItem<hldb::ContAssign>(gf->getStmt<hldb::GenBlock>());
  ASSERT_NE(ca, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(ca->getRhs());
    ASSERT_NE(c, nullptr) << "1'b0";
    EXPECT_EQ(c->getDecompile(), std::string_view("1'b0")) << "1'b0";
  }
}

TEST_F(GenForUnnamedSingleItemTest, CompilesWithoutErrors) {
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
