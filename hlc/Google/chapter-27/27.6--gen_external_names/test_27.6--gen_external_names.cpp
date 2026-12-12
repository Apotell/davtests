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

// IEEE 1800-2023 Sec 27.6, example: "Each generate construct in a given scope is assigned a
// number. The number will be 1 for the construct that appears textually first in that scope and
// will increase by 1 for each subsequent generate construct in that scope. All unnamed generate
// blocks will be given the name genblk<n> ... If such a name would conflict with an explicitly
// declared name, then leading zeros are added". Module top has five generate constructs: two
// if-else (blocks genblk1 and genblk02, since parameter genblk2 exists), loop g1 (construct 3,
// explicitly named), a loop with an unnamed block (genblk4) and an if (genblk5); nested unnamed
// blocks restart at genblk1 inside g1 and genblk4. The genblk names are given to the generate
// block instances, so they are checked only on an elaborated model.
// Source: tests/Google/chapter-27/27.6--gen_external_names.sv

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
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_var.h>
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

class GenExternalNamesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.6--gen_external_names.hlc"}); }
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
    ASSERT_NE(block, nullptr);
    EXPECT_TRUE(block->getImplicitDecl()) << "the block has no name in the source";
    EXPECT_NE(hldb::findByName<hldb::Variable>(var, block->getVariables()), nullptr) << var;
  }
};

TEST_F(GenExternalNamesTest, FiveGenerateConstructsInOrder) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getGenStmts(), nullptr);
  ASSERT_EQ(top->getGenStmts()->size(), 5u);
  EXPECT_EQ(top->getGenStmts()->at(0)->getAnyType(), hldb::AnyType::GenIfElse);
  EXPECT_EQ(top->getGenStmts()->at(1)->getAnyType(), hldb::AnyType::GenIfElse);
  EXPECT_EQ(top->getGenStmts()->at(2)->getAnyType(), hldb::AnyType::GenFor);
  EXPECT_EQ(top->getGenStmts()->at(3)->getAnyType(), hldb::AnyType::GenFor);
  EXPECT_EQ(top->getGenStmts()->at(4)->getAnyType(), hldb::AnyType::GenIf);
}

TEST_F(GenExternalNamesTest, UnnamedBlocksAreImplicit) {
  for (size_t k = 0; k < 2; ++k) {
    const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("top", k);
    ASSERT_NE(gie, nullptr) << k;
    expectUnnamed(gie->getStmt<hldb::GenBlock>(), "a");
    expectUnnamed(gie->getElseStmt<hldb::GenBlock>(), "b");
  }
  const hldb::GenIf *const last = genStmt<hldb::GenIf>("top", 4);
  ASSERT_NE(last, nullptr);
  expectUnnamed(last->getStmt<hldb::GenBlock>(), "a");
}

TEST_F(GenExternalNamesTest, LoopBlocksAndTheirNestedBlocks) {
  const hldb::GenFor *const l3 = genStmt<hldb::GenFor>("top", 2);
  ASSERT_NE(l3, nullptr);
  const hldb::GenBlock *const g1 = l3->getStmt<hldb::GenBlock>();
  ASSERT_NE(g1, nullptr);
  EXPECT_EQ(g1->getName(), std::string_view("g1"));
  EXPECT_FALSE(g1->getImplicitDecl());
  const hldb::GenIf *const in3 = firstItem<hldb::GenIf>(g1);
  ASSERT_NE(in3, nullptr);
  expectUnnamed(in3->getStmt<hldb::GenBlock>(), "a");
  const hldb::GenFor *const l4 = genStmt<hldb::GenFor>("top", 3);
  ASSERT_NE(l4, nullptr);
  const hldb::GenBlock *const b4 = l4->getStmt<hldb::GenBlock>();
  ASSERT_NE(b4, nullptr) << "27.4: the loop body is a generate block even without begin-end";
  EXPECT_TRUE(b4->getImplicitDecl());
  const hldb::GenIf *const in4 = firstItem<hldb::GenIf>(b4);
  ASSERT_NE(in4, nullptr);
  expectUnnamed(in4->getStmt<hldb::GenBlock>(), "a");
}

TEST_F(GenExternalNamesTest, ExternalNames) {
  if (!m_design->getElaborated()) GTEST_SKIP() << "Sec 27.6 names the generate block instances. " << kElab;
  const hldb::GenIfElse *const c1 = genStmt<hldb::GenIfElse>("top", 0);
  const hldb::GenIfElse *const c2 = genStmt<hldb::GenIfElse>("top", 1);
  const hldb::GenFor *const c4 = genStmt<hldb::GenFor>("top", 3);
  const hldb::GenIf *const c5 = genStmt<hldb::GenIf>("top", 4);
  ASSERT_NE(c1, nullptr);
  ASSERT_NE(c2, nullptr);
  ASSERT_NE(c4, nullptr);
  ASSERT_NE(c5, nullptr);
  ASSERT_NE(c1->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(c1->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk1"));
  ASSERT_NE(c2->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(c2->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk02"));
  ASSERT_NE(c4->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(c4->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk4"));
  const hldb::GenIf *const in4 = firstItem<hldb::GenIf>(c4->getStmt<hldb::GenBlock>());
  ASSERT_NE(in4, nullptr);
  ASSERT_NE(in4->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(in4->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk1"));
  ASSERT_NE(c5->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(c5->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk5"));
}

TEST_F(GenExternalNamesTest, ParameterGenvarAndConditions) {
  const hldb::Module *const m = getModule("top");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "genblk2", "0", false);
  EXPECT_NE(hldb::findByName<hldb::GenVar>("i", m->getGenVars()), nullptr) << "genvar i";
  for (size_t k = 0; k < 2; ++k) {
    const hldb::GenIfElse *const gie = genStmt<hldb::GenIfElse>("top", k);
    ASSERT_NE(gie, nullptr) << k;
    EXPECT_EQ(rootActual(gie->getCondition()), hldb::findByName<hldb::Parameter>("genblk2", m->getParameters()))
        << "if (genblk2)";
  }
  for (size_t k = 2; k < 4; ++k) {
    const hldb::GenFor *const gf = genStmt<hldb::GenFor>("top", k);
    expectScheme(gf, "i", "0", vpiLtOp);
    if (HasFatalFailure()) return;
    const hldb::Constant *const bound = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(bound, nullptr) << k;
    EXPECT_EQ(bound->getDecompile(), std::string_view("1"));
  }
  const hldb::GenIf *const last = genStmt<hldb::GenIf>("top", 4);
  ASSERT_NE(last, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(last->getCondition());
    ASSERT_NE(c, nullptr) << "if (1)";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "if (1)";
  }
}

TEST_F(GenExternalNamesTest, CompilesWithoutErrors) {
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
