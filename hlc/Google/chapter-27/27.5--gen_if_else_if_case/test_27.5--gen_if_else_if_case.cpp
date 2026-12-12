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

// IEEE 1800-2023 Sec 27.5, Example 1: if-generate on p with directly nested if/else-if (on q)
// and case (on q) constructs, whose four alternative blocks are all named u1. Sec 27.5: "If a
// generate block in a conditional generate construct consists of only one item that is itself a
// conditional generate construct and if that item is not surrounded by begin-end keywords, then
// this generate block is not treated as a separate scope." Because at most one block is
// instantiated, all four may be named u1. 'else ;' is a null generate block that makes the
// following else belong to the outer if ("the else always belongs to the nearest if construct").
// Source: tests/Google/chapter-27/27.5--gen_if_else_if_case.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/case_item.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gate.h>
#include <hldb/gen_block.h>
#include <hldb/gen_case.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenIfElseIfCaseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_if_else_if_case.hlc"}); }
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

  // What the root reference of terminal 'index' of a gate is bound to.
  static const hldb::Any *termActual(const hldb::Gate *gate, size_t index) {
    if ((gate == nullptr) || (gate->getPrimTerms() == nullptr) || (index >= gate->getPrimTerms()->size())) {
      return nullptr;
    }
    return rootActual(gate->getPrimTerms()->at(index)->getExpr());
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

  static const hldb::Parameter *getParam(std::string_view name) {
    const hldb::Module *const m = getModule("test");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, m->getParameters());
  }

  // Block u1 holding gate g1 of primitive type 'prim' on nets a, b and c.
  static void checkU1(const hldb::GenBlock *block, int32_t prim) {
    ASSERT_NE(block, nullptr);
    EXPECT_EQ(block->getName(), std::string_view("u1"));
    const hldb::Gate *const g1 = hldb::findByName<hldb::Gate>("g1", block->getPrimitives());
    ASSERT_NE(g1, nullptr);
    EXPECT_EQ(g1->getPrimType(), prim);
    const hldb::Module *const m = getModule("test");
    ASSERT_NE(m, nullptr);
    EXPECT_EQ(termActual(g1, 0), hldb::findByName<hldb::Net>("a", m->getNets()));
    EXPECT_EQ(termActual(g1, 1), hldb::findByName<hldb::Net>("b", m->getNets()));
    EXPECT_EQ(termActual(g1, 2), hldb::findByName<hldb::Net>("c", m->getNets()));
  }

  // 'cond' is '<param> == <value>'.
  static void expectEq(const hldb::Any *cond, std::string_view param, std::string_view value) {
    const hldb::Operation *const eq = any_cast<hldb::Operation>(cond);
    ASSERT_NE(eq, nullptr) << param << " == " << value;
    EXPECT_EQ(eq->getOpType(), vpiEqOp);
    ASSERT_NE(eq->getOperands(), nullptr);
    ASSERT_EQ(eq->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(eq->getOperands()->at(0)), getParam(param));
    const hldb::Constant *const c = any_cast<hldb::Constant>(eq->getOperands()->at(1));
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->getDecompile(), value);
  }
};

TEST_F(GenIfElseIfCaseTest, OuterIfOnP) {
  const hldb::GenIfElse *const outer = genStmt<hldb::GenIfElse>("test", 0);
  ASSERT_NE(outer, nullptr) << "'if (p == 1) ... else if (p == 2) ...'";
  const hldb::Operation *const eq = outer->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr);
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_FALSE(eq->getOperands()->empty());
  EXPECT_EQ(rootActual(eq->getOperands()->at(0)), getParam("p"));
}

TEST_F(GenIfElseIfCaseTest, DirectlyNestedIfIsNotWrappedInBlock) {
  const hldb::GenIfElse *const outer = genStmt<hldb::GenIfElse>("test", 0);
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getStmt(), nullptr);
  EXPECT_EQ(outer->getStmt()->getAnyType(), hldb::AnyType::GenIfElse) << "27.5: directly nested, no extra scope";
  ASSERT_NE(outer->getElseStmt(), nullptr);
  EXPECT_EQ(outer->getElseStmt()->getAnyType(), hldb::AnyType::GenIf) << "'else if (p == 2)', no extra scope";
}

TEST_F(GenIfElseIfCaseTest, QZeroBlockHoldsAndGate) {
  const hldb::GenIfElse *const outer = genStmt<hldb::GenIfElse>("test", 0);
  ASSERT_NE(outer, nullptr);
  const hldb::GenIfElse *const q0 = outer->getStmt<hldb::GenIfElse>();
  ASSERT_NE(q0, nullptr);
  checkU1(q0->getStmt<hldb::GenBlock>(), vpiAndPrim);
}

TEST_F(GenIfElseIfCaseTest, QTwoBlockHoldsOrGateAndElseIsNull) {
  const hldb::GenIfElse *const outer = genStmt<hldb::GenIfElse>("test", 0);
  ASSERT_NE(outer, nullptr);
  const hldb::GenIfElse *const q0 = outer->getStmt<hldb::GenIfElse>();
  ASSERT_NE(q0, nullptr);
  const hldb::GenIfElse *const q2 = q0->getElseStmt<hldb::GenIfElse>();
  ASSERT_NE(q2, nullptr) << "'else if (q == 2) ... else ;'";
  checkU1(q2->getStmt<hldb::GenBlock>(), vpiOrPrim);
  const hldb::GenBlock *const null = q2->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(null, nullptr) << "'else ;' is a null generate block";
  EXPECT_TRUE((null->getStmts() == nullptr) || null->getStmts()->empty());
  EXPECT_TRUE(null->getImplicitDecl()) << "the null generate block has no name";
}

TEST_F(GenIfElseIfCaseTest, PTwoCaseHoldsXorAndXnorBlocks) {
  const hldb::GenIfElse *const outer = genStmt<hldb::GenIfElse>("test", 0);
  ASSERT_NE(outer, nullptr);
  const hldb::GenIf *const p2 = outer->getElseStmt<hldb::GenIf>();
  ASSERT_NE(p2, nullptr);
  const hldb::GenCase *const gc = p2->getStmt<hldb::GenCase>();
  ASSERT_NE(gc, nullptr) << "27.5: the case is directly nested in 'if (p == 2)'";
  EXPECT_EQ(rootActual(gc->getCondition()), getParam("q"));
  ASSERT_NE(gc->getCaseItems(), nullptr);
  ASSERT_EQ(gc->getCaseItems()->size(), 2u);
  const hldb::CaseItem *const first = gc->getCaseItems()->at(0);
  ASSERT_NE(first->getExprs(), nullptr);
  EXPECT_EQ(first->getExprs()->size(), 3u) << "0, 1, 2:";
  checkU1(first->getStmt<hldb::GenBlock>(), vpiXorPrim);
  const hldb::CaseItem *const dflt = gc->getCaseItems()->at(1);
  EXPECT_TRUE((dflt->getExprs() == nullptr) || dflt->getExprs()->empty()) << "default:";
  checkU1(dflt->getStmt<hldb::GenBlock>(), vpiXnorPrim);
}

TEST_F(GenIfElseIfCaseTest, ParametersNetsAndConditions) {
  const hldb::Module *const m = getModule("test");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "p", "0", false);
  expectParam(m->getParameters(), "q", "0", false);
  for (const char *const n : {"a", "b", "c"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(n, m->getNets());
    ASSERT_NE(net, nullptr) << n;
    EXPECT_EQ(net->getNetType(), vpiWire) << n;
  }
  const hldb::GenIfElse *const outer = genStmt<hldb::GenIfElse>("test", 0);
  ASSERT_NE(outer, nullptr);
  expectEq(outer->getCondition(), "p", "1");
  const hldb::GenIfElse *const q0 = outer->getStmt<hldb::GenIfElse>();
  ASSERT_NE(q0, nullptr);
  expectEq(q0->getCondition(), "q", "0");
  const hldb::GenIfElse *const q2 = q0->getElseStmt<hldb::GenIfElse>();
  ASSERT_NE(q2, nullptr);
  expectEq(q2->getCondition(), "q", "2");
  const hldb::GenIf *const p2 = outer->getElseStmt<hldb::GenIf>();
  ASSERT_NE(p2, nullptr);
  expectEq(p2->getCondition(), "p", "2");
  const hldb::GenCase *const gc = p2->getStmt<hldb::GenCase>();
  ASSERT_NE(gc, nullptr);
  ASSERT_NE(gc->getCaseItems(), nullptr);
  ASSERT_FALSE(gc->getCaseItems()->empty());
  const hldb::CaseItem *const first = gc->getCaseItems()->at(0);
  ASSERT_NE(first->getExprs(), nullptr);
  ASSERT_EQ(first->getExprs()->size(), 3u);
  const char *const values[] = {"0", "1", "2"};
  for (size_t k = 0; k < 3; ++k) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(first->getExprs()->at(k));
    ASSERT_NE(c, nullptr) << k;
    EXPECT_EQ(c->getDecompile(), std::string_view(values[k]));
  }
}

TEST_F(GenIfElseIfCaseTest, CompilesWithoutErrors) {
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
