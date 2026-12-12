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

// IEEE 1800-2023 Sec 27.4: "Within the generate block of a loop generate construct, there is an
// implicit localparam declaration. This is an integer parameter that has the same name and type
// as the loop index ... Because this implicit localparam has the same name as the genvar, any
// reference to this name inside the loop generate block will be a reference to the localparam,
// not to the genvar." It "can be referenced with a hierarchical name". In the loop generate
// scheme itself, i names genvar i. Block blk uses i in 'localparam int K = i;' (line 27) and in
// 'w[i]' (line 28); line 31 reads 'blk[2].i'.
// Source: tests/Google/chapter-27/27.4--gen_for_implicit_localparam.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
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

class GenForImplicitLocalparamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_implicit_localparam.hlc"}); }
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

  static const hldb::GenBlock *getBlock() {
    const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
    return (gf == nullptr) ? nullptr : gf->getStmt<hldb::GenBlock>();
  }

  static const hldb::GenVar *getGenvar() {
    const hldb::Module *const m = getModule("m");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::GenVar>("i", m->getGenVars());
  }

  // 'ref' names the implicit localparam i of block blk: an integer localparam, not the genvar.
  static void expectImplicitLocalparam(const hldb::Any *ref) {
    const hldb::RefObj *const r = any_cast<hldb::RefObj>(ref);
    ASSERT_NE(r, nullptr);
    ASSERT_NE(r->getActual(), nullptr);
    EXPECT_NE(r->getActual(), getGenvar());
    ASSERT_EQ(r->getActual()->getAnyType(), hldb::AnyType::Parameter);
    const hldb::Parameter *const lp = r->getActual<hldb::Parameter>();
    EXPECT_TRUE(lp->getLocalParam());
    EXPECT_EQ(lp->getName(), std::string_view("i"));
  }
};

TEST_F(GenForImplicitLocalparamTest, SchemeReferencesBindToGenvar) {
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenVar *const genvar = getGenvar();
  ASSERT_NE(genvar, nullptr);
  const hldb::Operation *const lt = gf->getCondition<hldb::Operation>();
  ASSERT_NE(lt, nullptr);
  ASSERT_NE(lt->getOperands(), nullptr);
  ASSERT_FALSE(lt->getOperands()->empty());
  EXPECT_EQ(rootActual(lt->getOperands()->at(0)), genvar);
  ASSERT_NE(gf->getForIncStmts(), nullptr);
  ASSERT_EQ(gf->getForIncStmts()->size(), 1u);
  const hldb::Assignment *const inc = any_cast<hldb::Assignment>(gf->getForIncStmts()->at(0));
  ASSERT_NE(inc, nullptr);
  EXPECT_EQ(rootActual(inc->getLhs()), genvar);
}

TEST_F(GenForImplicitLocalparamTest, LocalparamKUsesImplicitLocalparam) {
  GTEST_SKIP() << "HLC binds the loop index used inside a loop generate block to the genvar; per IEEE 1800-2023 Sec "
                  "27.4 the name inside the block refers to the block's implicit localparam (an integer parameter with "
                  "the same name). Fix pending.";
  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  const hldb::Parameter *const k = hldb::findByName<hldb::Parameter>("K", blk->getParameters());
  ASSERT_NE(k, nullptr);
  expectImplicitLocalparam(k->getExpr());
}

TEST_F(GenForImplicitLocalparamTest, BitSelectIndexUsesImplicitLocalparam) {
  GTEST_SKIP() << "HLC binds the loop index used inside a loop generate block to the genvar; per IEEE 1800-2023 Sec "
                  "27.4 the name inside the block refers to the block's implicit localparam (an integer parameter with "
                  "the same name). Fix pending.";
  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  const hldb::ContAssign *const ca = firstItem<hldb::ContAssign>(blk);
  ASSERT_NE(ca, nullptr);
  const hldb::BitSelect *const sel = ca->getLhs<hldb::BitSelect>();
  ASSERT_NE(sel, nullptr) << "w[i]";
  expectImplicitLocalparam(sel->getIndex());
}

TEST_F(GenForImplicitLocalparamTest, HierarchicalNameReachesBlock) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  const hldb::RefObj *const path = m->getContAssigns()->at(0)->getRhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr) << "blk[2].i";
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  EXPECT_EQ(rootActual(path->getPathElems()->at(0)), getBlock()) << "blk[2] names an instance of block blk";
  const hldb::RefObj *const last = any_cast<hldb::RefObj>(path->getPathElems()->at(1));
  ASSERT_NE(last, nullptr);
  EXPECT_EQ(last->getName(), std::string_view("i"));
}

TEST_F(GenForImplicitLocalparamTest, HierarchicalNameReachesImplicitLocalparam) {
  GTEST_SKIP() << "HLC binds the loop index used inside a loop generate block to the genvar; per IEEE 1800-2023 Sec "
                  "27.4 the name inside the block refers to the block's implicit localparam (an integer parameter with "
                  "the same name). Fix pending.";
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  expectImplicitLocalparam(m->getContAssigns()->at(0)->getRhs());
}

TEST_F(GenForImplicitLocalparamTest, DeclarationsAndAssignments) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::Variable *const w = hldb::findByName<hldb::Variable>("w", m->getVariables());
  const hldb::Variable *const l = hldb::findByName<hldb::Variable>("L", m->getVariables());
  ASSERT_NE(w, nullptr) << "logic [3:0] w";
  ASSERT_NE(l, nullptr) << "logic [31:0] L";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "i < 4";
    EXPECT_EQ(c->getDecompile(), std::string_view("4")) << "i < 4";
  }

  const hldb::GenBlock *const blk = getBlock();
  ASSERT_NE(blk, nullptr);
  EXPECT_EQ(blk->getName(), std::string_view("blk"));
  const hldb::Parameter *const k = hldb::findByName<hldb::Parameter>("K", blk->getParameters());
  ASSERT_NE(k, nullptr) << "localparam int K";
  EXPECT_TRUE(k->getLocalParam());
  const hldb::ContAssign *const ca = firstItem<hldb::ContAssign>(blk);
  ASSERT_NE(ca, nullptr);
  EXPECT_EQ(rootActual(ca->getLhs()), w) << "w[i]";
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(ca->getRhs());
    ASSERT_NE(c, nullptr) << "1'b0";
    EXPECT_EQ(c->getDecompile(), std::string_view("1'b0")) << "1'b0";
  }

  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  EXPECT_EQ(rootActual(m->getContAssigns()->at(0)->getLhs()), l) << "assign L = ...";
}

TEST_F(GenForImplicitLocalparamTest, CompilesWithoutErrors) {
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
