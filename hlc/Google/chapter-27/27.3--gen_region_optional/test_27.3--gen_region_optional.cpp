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

// IEEE 1800-2023 Sec 27.3: "The keywords generate and endgenerate may be used in a module to
// define a generate region. ... Use of generate regions is optional. There is no semantic
// difference in the module when a generate region is used." Module with_region wraps an
// if-generate (block g1) and a loop generate (block g2) in a generate region; module
// without_region writes the same two constructs without one.
// Source: tests/Google/chapter-27/27.3--gen_region_optional.sv

#include <hlc/Common/Session.h>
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

class GenRegionOptionalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_region_optional.hlc"}); }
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

  // The first statement of type T in a generate block.
  template <typename T>
  static const T *firstStmt(const hldb::GenBlock *block) {
    if ((block == nullptr) || (block->getStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const s : *block->getStmts()) {
      if (const T *const t = any_cast<T>(s)) return t;
    }
    return nullptr;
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

  // first: 'if (1) begin : g1 assign a = ...', second: 'for (...) begin : g2 assign b = ...'.
  static void checkConstructs(const hldb::Any *first, const hldb::Any *second, std::string_view module) {
    const hldb::Module *const m = getModule(module);
    ASSERT_NE(m, nullptr);
    const hldb::GenIf *const gi = any_cast<hldb::GenIf>(first);
    ASSERT_NE(gi, nullptr) << module;
    const hldb::GenBlock *const g1 = gi->getStmt<hldb::GenBlock>();
    ASSERT_NE(g1, nullptr) << module;
    EXPECT_EQ(g1->getName(), std::string_view("g1"));
    const hldb::ContAssign *const ca1 = firstStmt<hldb::ContAssign>(g1);
    ASSERT_NE(ca1, nullptr) << module;
    EXPECT_EQ(rootActual(ca1->getLhs()), hldb::findByName<hldb::Variable>("a", m->getVariables())) << module;
    const hldb::GenFor *const gf = any_cast<hldb::GenFor>(second);
    ASSERT_NE(gf, nullptr) << module;
    const hldb::GenBlock *const g2 = gf->getStmt<hldb::GenBlock>();
    ASSERT_NE(g2, nullptr) << module;
    EXPECT_EQ(g2->getName(), std::string_view("g2"));
    const hldb::ContAssign *const ca2 = firstStmt<hldb::ContAssign>(g2);
    ASSERT_NE(ca2, nullptr) << module;
    EXPECT_EQ(rootActual(ca2->getLhs()), hldb::findByName<hldb::Variable>("b", m->getVariables())) << module;
  }
};

TEST_F(GenRegionOptionalTest, WithRegionHoldsBothConstructs) {
  const hldb::GenRegion *const region = genStmt<hldb::GenRegion>("with_region", 0);
  ASSERT_NE(region, nullptr) << "generate ... endgenerate should be a generate region";
  ASSERT_NE(region->getStmts(), nullptr);
  ASSERT_EQ(region->getStmts()->size(), 2u);
  checkConstructs(region->getStmts()->at(0), region->getStmts()->at(1), "with_region");
}

TEST_F(GenRegionOptionalTest, WithoutRegionHasSameConstructs) {
  const hldb::Module *const m = getModule("without_region");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getGenStmts(), nullptr);
  ASSERT_EQ(m->getGenStmts()->size(), 2u);
  EXPECT_EQ(genStmt<hldb::GenRegion>("without_region", 0), nullptr);
  checkConstructs(m->getGenStmts()->at(0), m->getGenStmts()->at(1), "without_region");
}

TEST_F(GenRegionOptionalTest, ConditionsSchemesAndValues) {
  for (const char *const name : {"with_region", "without_region"}) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getGenStmts(), nullptr) << name;
    const hldb::AnyCollection *stmts = m->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(stmts->at(0))) stmts = r->getStmts();
    ASSERT_NE(stmts, nullptr) << name;
    ASSERT_EQ(stmts->size(), 2u) << name;
    const hldb::GenIf *const gi = any_cast<hldb::GenIf>(stmts->at(0));
    ASSERT_NE(gi, nullptr) << name;
    const hldb::Constant *const one = gi->getCondition<hldb::Constant>();
    ASSERT_NE(one, nullptr) << name;
    EXPECT_EQ(one->getDecompile(), std::string_view("1")) << name;
    const hldb::ContAssign *const ca1 = firstStmt<hldb::ContAssign>(gi->getStmt<hldb::GenBlock>());
    ASSERT_NE(ca1, nullptr) << name;
    ASSERT_NE(ca1->getRhs<hldb::Constant>(), nullptr) << name;
    EXPECT_EQ(ca1->getRhs<hldb::Constant>()->getDecompile(), std::string_view("1'b0")) << name;
    const hldb::GenFor *const gf = any_cast<hldb::GenFor>(stmts->at(1));
    expectScheme(gf, "i", "0", vpiLtOp);
    if (HasFatalFailure()) return;
    const hldb::Constant *const bound = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(bound, nullptr) << name;
    EXPECT_EQ(bound->getDecompile(), std::string_view("1")) << name;
    const hldb::ContAssign *const ca2 = firstStmt<hldb::ContAssign>(gf->getStmt<hldb::GenBlock>());
    ASSERT_NE(ca2, nullptr) << name;
    ASSERT_NE(ca2->getRhs<hldb::Constant>(), nullptr) << name;
    EXPECT_EQ(ca2->getRhs<hldb::Constant>()->getDecompile(), std::string_view("1'b1")) << name;
  }
}

TEST_F(GenRegionOptionalTest, VariablesDeclared) {
  for (const char *const name : {"with_region", "without_region"}) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    EXPECT_NE(hldb::findByName<hldb::Variable>("a", m->getVariables()), nullptr) << name << " logic a";
    EXPECT_NE(hldb::findByName<hldb::Variable>("b", m->getVariables()), nullptr) << name << " logic b";
  }
}

TEST_F(GenRegionOptionalTest, CompilesWithoutErrors) {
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
