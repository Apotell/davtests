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

// IEEE 1800-2023 Sec 27.4 / Syntax 27-1: genvar_iteration ::= genvar_identifier
// assignment_operator genvar_expression | inc_or_dec_operator genvar_identifier |
// genvar_identifier inc_or_dec_operator. The five loops iterate with 'a = a + 2', 'b += 1',
// '++c', 'd--' and 'e >>= 1'; each iteration assigns the loop's own genvar.
// Source: tests/Google/chapter-27/27.4--gen_for_iteration_forms.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenForIterationFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.4--gen_for_iteration_forms.hlc"}); }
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

  static const hldb::Any *getIteration(size_t index) {
    const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", index);
    if ((gf == nullptr) || (gf->getForIncStmts() == nullptr) || (gf->getForIncStmts()->size() != 1)) return nullptr;
    return gf->getForIncStmts()->at(0);
  }

  static const hldb::Assignment *getAssignment(size_t index) { return any_cast<hldb::Assignment>(getIteration(index)); }

  static const hldb::Operation *getOperation(size_t index) { return any_cast<hldb::Operation>(getIteration(index)); }

  static const hldb::Variable *getGenvar(std::string_view name) {
    const hldb::Module *const m = getModule("m");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, m->getVariables());
  }
};

TEST_F(GenForIterationFormsTest, PlainAssignment) {
  const hldb::Assignment *const inc = getAssignment(0);
  ASSERT_NE(inc, nullptr) << "a = a + 2";
  EXPECT_EQ(inc->getOpType(), vpiAssignmentOp);
  EXPECT_EQ(rootActual(inc->getLhs()), getGenvar("a"));
  const hldb::Operation *const add = inc->getRhs<hldb::Operation>();
  ASSERT_NE(add, nullptr);
  EXPECT_EQ(add->getOpType(), vpiAddOp);
}

TEST_F(GenForIterationFormsTest, CompoundAddAssignment) {
  const hldb::Assignment *const inc = getAssignment(1);
  ASSERT_NE(inc, nullptr) << "b += 1";
  EXPECT_EQ(inc->getOpType(), vpiAddOp);
  EXPECT_EQ(rootActual(inc->getLhs()), getGenvar("b"));
}

TEST_F(GenForIterationFormsTest, PrefixIncrement) {
  const hldb::Operation *const inc = getOperation(2);
  ASSERT_NE(inc, nullptr) << "++c";
  EXPECT_EQ(inc->getOpType(), vpiPreIncOp);
  ASSERT_NE(inc->getOperands(), nullptr);
  ASSERT_EQ(inc->getOperands()->size(), 1u);
  EXPECT_EQ(rootActual(inc->getOperands()->at(0)), getGenvar("c"));
}

TEST_F(GenForIterationFormsTest, PostfixDecrement) {
  const hldb::Operation *const dec = getOperation(3);
  ASSERT_NE(dec, nullptr) << "d--";
  EXPECT_EQ(dec->getOpType(), vpiPostDecOp);
  ASSERT_NE(dec->getOperands(), nullptr);
  ASSERT_EQ(dec->getOperands()->size(), 1u);
  EXPECT_EQ(rootActual(dec->getOperands()->at(0)), getGenvar("d"));
}

TEST_F(GenForIterationFormsTest, CompoundShiftAssignment) {
  const hldb::Assignment *const inc = getAssignment(4);
  ASSERT_NE(inc, nullptr) << "e >>= 1";
  EXPECT_EQ(inc->getOpType(), vpiRShiftOp);
  EXPECT_EQ(rootActual(inc->getLhs()), getGenvar("e"));
}

TEST_F(GenForIterationFormsTest, InitializationsConditionsAndBlocks) {
  const char *const genvars[] = {"a", "b", "c", "d", "e"};
  const char *const inits[] = {"0", "0", "0", "3", "8"};
  const int32_t ops[] = {vpiLtOp, vpiLtOp, vpiLtOp, vpiGtOp, vpiGtOp};
  const char *const bounds[] = {"4", "4", "4", "0", "1"};
  const char *const blocks[] = {"ga", "gb", "gc", "gd", "ge"};
  for (size_t k = 0; k < 5; ++k) {
    const hldb::GenFor *const gf = genStmt<hldb::GenFor>("m", k);
    expectScheme(gf, genvars[k], inits[k], ops[k]);
    if (HasFatalFailure()) return;
    const hldb::Constant *const bound = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(bound, nullptr) << genvars[k];
    EXPECT_EQ(bound->getDecompile(), std::string_view(bounds[k])) << genvars[k];
    ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr) << genvars[k];
    EXPECT_EQ(gf->getStmt<hldb::GenBlock>()->getName(), std::string_view(blocks[k]));
    EXPECT_NE(getGenvar(genvars[k]), nullptr) << "genvar " << genvars[k];
  }
}

TEST_F(GenForIterationFormsTest, CompilesWithoutErrors) {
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
