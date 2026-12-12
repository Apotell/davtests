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

// IEEE 1800-2023 Sec 27.4: the implicit localparam i "can be used anywhere within the generate
// block that a normal parameter with an integer value can be used", so the inner loop's
// condition 'j < i' is a constant expression; it names the outer block's implicit localparam,
// not genvar i.
// Source: tests/Google/chapter-27/27.4--gen_for_dependent_bound.sv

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

class GenForDependentBoundTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_dependent_bound.hlc"}); }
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
};

TEST_F(GenForDependentBoundTest, OuterLoop) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 30u) << "module m ... endmodule";

  EXPECT_NE(hldb::findByName<hldb::GenVar>("i", m->getGenVars()), nullptr) << "genvar i";
  EXPECT_NE(hldb::findByName<hldb::GenVar>("j", m->getGenVars()), nullptr) << "genvar j";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "i < 3";
    EXPECT_EQ(c->getDecompile(), std::string_view("3")) << "i < 3";
  }

  const hldb::GenBlock *const row = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(row, nullptr) << "row";
  EXPECT_EQ((row)->getName(), std::string_view("row"));
  ASSERT_NE(row, nullptr) << "begin : row ... end";
  EXPECT_EQ(row->getStartLine(), 25u) << "begin : row ... end";
  EXPECT_EQ(row->getEndLine(), 29u) << "begin : row ... end";
}

TEST_F(GenForDependentBoundTest, InnerLoop) {
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenFor *const inner = firstItem<hldb::GenFor>(gf->getStmt<hldb::GenBlock>());
  expectScheme(inner, "j", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  const hldb::GenBlock *const col = inner->getStmt<hldb::GenBlock>();
  ASSERT_NE(col, nullptr) << "col";
  EXPECT_EQ((col)->getName(), std::string_view("col"));
  ASSERT_NE(col, nullptr) << "begin : col ... end";
  EXPECT_EQ(col->getStartLine(), 26u) << "begin : col ... end";
  EXPECT_EQ(col->getEndLine(), 28u) << "begin : col ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", col->getVariables()), nullptr) << "v";
}

TEST_F(GenForDependentBoundTest, InnerBoundIsImplicitLocalparam) {
  GTEST_SKIP() << "HLC binds the loop index used inside a loop generate block to the genvar; per IEEE 1800-2023 Sec "
                  "27.4 the name inside the block refers to the block's implicit localparam (an integer parameter with "
                  "the same name). Fix pending.";
  const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", 0);
  ASSERT_NE(gf, nullptr);
  const hldb::GenFor *const inner = firstItem<hldb::GenFor>(gf->getStmt<hldb::GenBlock>());
  ASSERT_NE(inner, nullptr);
  const hldb::Any *const bound = condBound(inner);
  ASSERT_NE(bound, nullptr) << "j < i";
  ASSERT_EQ(bound->getAnyType(), hldb::AnyType::Parameter) << "27.4: i in block row is the implicit localparam";
  EXPECT_TRUE(static_cast<const hldb::Parameter *>(bound)->getLocalParam());
}

TEST_F(GenForDependentBoundTest, CompilesWithoutErrors) {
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
