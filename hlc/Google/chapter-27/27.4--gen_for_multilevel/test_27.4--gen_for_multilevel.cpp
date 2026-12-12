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

// IEEE 1800-2023 Sec 27.4, Example 5: a multilevel generate loop. Loop block B1 holds instance
// N1 (of M1), loop block B2 (instance N2 of M2 and loop block B3 with instance N3 of M3) and
// if-generate block B4 (condition i>0), which holds loop block B5 with instance N4 of M4. The
// hierarchical names (B1[i].B2[j].B3[k].N3 and so on) exist only in the elaborated hierarchy;
// this test checks the nesting the definitions hold.
// Source: tests/Google/chapter-27/27.4--gen_for_multilevel.sv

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
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenForMultilevelTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_multilevel.hlc"}); }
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

  static const hldb::GenBlock *getB1() {
    const hldb::GenRegion *const region = genStmt<hldb::GenRegion>("top", 0);
    if ((region == nullptr) || (region->getStmts() == nullptr) || (region->getStmts()->size() != 1)) return nullptr;
    const hldb::GenFor *const l1 = any_cast<hldb::GenFor>(region->getStmts()->at(0));
    return (l1 == nullptr) ? nullptr : l1->getStmt<hldb::GenBlock>();
  }

  static void checkInstance(const hldb::GenBlock *block, std::string_view inst, std::string_view module) {
    const hldb::RefInstance *const ri = hldb::findByName<hldb::RefInstance>(inst, block->getRefInstances());
    ASSERT_NE(ri, nullptr) << inst << " not found in block " << block->getName();
    ASSERT_NE(ri->getTypespec(), nullptr) << inst;
    const hldb::ModuleTypespec *const mt = ri->getTypespec()->getActual<hldb::ModuleTypespec>();
    ASSERT_NE(mt, nullptr) << inst;
    EXPECT_EQ(mt->getDefName(), module) << inst;
  }
};

TEST_F(GenForMultilevelTest, B1HoldsN1LoopB2AndIfB4) {
  const hldb::GenBlock *const b1 = getB1();
  ASSERT_NE(b1, nullptr);
  EXPECT_EQ(b1->getName(), std::string_view("B1"));
  checkInstance(b1, "N1", "M1");
  EXPECT_NE(firstItem<hldb::GenFor>(b1), nullptr) << "loop B2";
  EXPECT_NE(firstItem<hldb::GenIf>(b1), nullptr) << "if (i>0) B4";
}

TEST_F(GenForMultilevelTest, B2HoldsN2AndLoopB3) {
  const hldb::GenBlock *const b1 = getB1();
  ASSERT_NE(b1, nullptr);
  const hldb::GenFor *const l2 = firstItem<hldb::GenFor>(b1);
  ASSERT_NE(l2, nullptr);
  const hldb::GenBlock *const b2 = l2->getStmt<hldb::GenBlock>();
  ASSERT_NE(b2, nullptr);
  EXPECT_EQ(b2->getName(), std::string_view("B2"));
  checkInstance(b2, "N2", "M2");
  const hldb::GenFor *const l3 = firstItem<hldb::GenFor>(b2);
  ASSERT_NE(l3, nullptr);
  const hldb::GenBlock *const b3 = l3->getStmt<hldb::GenBlock>();
  ASSERT_NE(b3, nullptr);
  EXPECT_EQ(b3->getName(), std::string_view("B3"));
  checkInstance(b3, "N3", "M3");
}

TEST_F(GenForMultilevelTest, B4IsConditionalAndHoldsLoopB5) {
  const hldb::GenBlock *const b1 = getB1();
  ASSERT_NE(b1, nullptr);
  const hldb::GenIf *const gi = firstItem<hldb::GenIf>(b1);
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const gt = gi->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr) << "i>0";
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  const hldb::GenBlock *const b4 = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(b4, nullptr);
  EXPECT_EQ(b4->getName(), std::string_view("B4"));
  const hldb::GenFor *const l5 = firstItem<hldb::GenFor>(b4);
  ASSERT_NE(l5, nullptr);
  const hldb::GenBlock *const b5 = l5->getStmt<hldb::GenBlock>();
  ASSERT_NE(b5, nullptr);
  EXPECT_EQ(b5->getName(), std::string_view("B5"));
  checkInstance(b5, "N4", "M4");
}

TEST_F(GenForMultilevelTest, ParameterGenvarsAndModules) {
  const hldb::Module *const m = getModule("top");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "SIZE", "2", false);
  for (const char *const g : {"i", "j", "k", "m"}) {
    EXPECT_NE(hldb::findByName<hldb::GenVar>(g, m->getGenVars()), nullptr) << "genvar " << g;
  }
  for (const char *const name : {"M1", "M2", "M3", "M4"}) EXPECT_NE(getModule(name), nullptr) << name;
}

TEST_F(GenForMultilevelTest, LoopSchemes) {
  const hldb::Module *const m = getModule("top");
  ASSERT_NE(m, nullptr);

  const hldb::Parameter *const size = hldb::findByName<hldb::Parameter>("SIZE", m->getParameters());
  ASSERT_NE(size, nullptr);
  const hldb::GenRegion *const region = genStmt<hldb::GenRegion>("top", 0);
  ASSERT_NE(region, nullptr);
  ASSERT_NE(region->getStmts(), nullptr);
  ASSERT_EQ(region->getStmts()->size(), 1u);
  const hldb::GenFor *const l1 = any_cast<hldb::GenFor>(region->getStmts()->at(0));
  expectScheme(l1, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(l1), size);
  const hldb::GenBlock *const b1 = l1->getStmt<hldb::GenBlock>();
  const hldb::GenFor *const l2 = firstItem<hldb::GenFor>(b1);
  expectScheme(l2, "j", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(l2), size);
  const hldb::GenFor *const l3 = firstItem<hldb::GenFor>(l2->getStmt<hldb::GenBlock>());
  expectScheme(l3, "k", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(l3), size);
  const hldb::GenIf *const b4if = firstItem<hldb::GenIf>(b1);
  ASSERT_NE(b4if, nullptr);
  const hldb::Operation *const gt = b4if->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr);
  ASSERT_NE(gt->getOperands(), nullptr);
  ASSERT_EQ(gt->getOperands()->size(), 2u);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gt->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "i>0";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "i>0";
  }

  const hldb::GenFor *const l5 = firstItem<hldb::GenFor>(b4if->getStmt<hldb::GenBlock>());
  expectScheme(l5, "m", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(l5), size);
}

TEST_F(GenForMultilevelTest, CompilesWithoutErrors) {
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
