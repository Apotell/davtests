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

// IEEE 1800-2023 Sec 27.2 and Syntax 27-1: a generate block may hold any
// module_or_generate_item; package_or_generate_item_declaration includes data declarations (here
// a typedef and a variable of that type), class, task, covergroup and assertion item
// declarations (property p_a), and module_or_generate_item_declaration includes genvar
// declarations. Block g also holds a concurrent assertion ap and a loop generate construct
// indexed by its own genvar k. Module m_let has a let declaration (also an assertion item
// declaration) in generate block gl.
// Source: tests/Google/chapter-27/27.2--gen_block_decl_items.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/cover_group.h>
#include <hldb/cover_point.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_var.h>
#include <hldb/let_decl.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/property_decl.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/task.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenBlockDeclItemsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_block_decl_items.hlc"}); }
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

  // The first generate construct of type T in a generate block (vpiGenStmt).
  template <typename T>
  static const T *firstGenStmt(const hldb::GenBlock *block) {
    if ((block == nullptr) || (block->getGenStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const s : *block->getGenStmts()) {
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

  // Ports of module 'name', in order, with their directions.
  static void expectPorts(std::string_view name, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getPorts(), nullptr) << name;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << name;
    for (size_t k = 0; k < ports.size(); ++k) {
      const hldb::Port *const p = m->getPorts()->at(k);
      EXPECT_EQ(p->getName(), ports[k].first) << name << " port " << k;
      EXPECT_EQ(p->getDirection(), ports[k].second) << name << " port " << ports[k].first;
    }
  }

  static const hldb::GenBlock *getBlock() {
    const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
    return (gi == nullptr) ? nullptr : gi->getStmt<hldb::GenBlock>();
  }
};

TEST_F(GenBlockDeclItemsTest, TypedefAndVariable) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Typedef>("nib_t", g->getTypedefs()), nullptr) << "typedef logic [3:0] nib_t";
  const hldb::Variable *const n = hldb::findByName<hldb::Variable>("n", g->getVariables());
  ASSERT_NE(n, nullptr) << "nib_t n";
  const hldb::TypedefTypespec *const ts = hldb::getTypespec<hldb::TypedefTypespec>(n);
  ASSERT_NE(ts, nullptr) << "n has type nib_t";
  EXPECT_EQ(ts->getName(), std::string_view("nib_t"));
}

TEST_F(GenBlockDeclItemsTest, ClassInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>("C", g->getStmts());
  ASSERT_NE(c, nullptr) << "class C";
  EXPECT_NE(hldb::findByName<hldb::Variable>("x", c->getVariables()), nullptr) << "int x";
}

TEST_F(GenBlockDeclItemsTest, TaskInBlockWritesBlockVariable) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::Task *const t = hldb::findByName<hldb::Task>("t", g->getTaskFuncs());
  ASSERT_NE(t, nullptr) << "task t";
  EXPECT_EQ(t->getStartLine(), 30u);
  EXPECT_EQ(t->getEndLine(), 32u);
  EXPECT_TRUE(t->getAutomatic());
  const hldb::IODecl *const v = hldb::findByName<hldb::IODecl>("v", t->getIODecls());
  ASSERT_NE(v, nullptr) << "input int v";
  EXPECT_EQ(v->getDirection(), vpiInput);
  const hldb::Assignment *const a = t->getStmt<hldb::Assignment>();
  ASSERT_NE(a, nullptr) << "n = v[3:0]";
  EXPECT_EQ(rootActual(a->getLhs()), hldb::findByName<hldb::Variable>("n", g->getVariables()));
}

TEST_F(GenBlockDeclItemsTest, CovergroupInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::CoverGroup *const cg = hldb::findByName<hldb::CoverGroup>("cg", g->getCoverGroups());
  ASSERT_NE(cg, nullptr) << "covergroup cg";
  EXPECT_EQ(cg->getStartLine(), 33u);
  EXPECT_EQ(cg->getEndLine(), 35u);
  ASSERT_NE(cg->getStmts(), nullptr);
  ASSERT_EQ(cg->getStmts()->size(), 1u);
  const hldb::CoverPoint *const cp = any_cast<hldb::CoverPoint>(cg->getStmts()->at(0));
  ASSERT_NE(cp, nullptr) << "coverpoint n;";
  EXPECT_EQ(cp->getStartLine(), 34u);
  EXPECT_EQ(rootActual(cp->getExpr()), hldb::findByName<hldb::Variable>("n", g->getVariables()));
}

TEST_F(GenBlockDeclItemsTest, PropertyAndAssertionInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::PropertyDecl *const p = hldb::findByName<hldb::PropertyDecl>("p_a", g->getPropertyDecls());
  ASSERT_NE(p, nullptr) << "property p_a";
  EXPECT_EQ(p->getStartLine(), 36u);
  EXPECT_EQ(p->getEndLine(), 38u);
  ASSERT_NE(g->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(g->getConcurrentAssertions()->size(), 1u) << "ap: assert property (p_a);";
  EXPECT_EQ(g->getConcurrentAssertions()->at(0)->getAnyType(), hldb::AnyType::Assert);
  EXPECT_EQ(g->getConcurrentAssertions()->at(0)->getStartLine(), 39u);
}

TEST_F(GenBlockDeclItemsTest, GenvarAndNestedLoop) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::GenVar *const k = hldb::findByName<hldb::GenVar>("k", g->getGenVars());
  ASSERT_NE(k, nullptr) << "genvar k in block g";
  const hldb::GenFor *const gf = firstGenStmt<hldb::GenFor>(g);
  expectScheme(gf, "k", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(rootActual(gf->getCondition<hldb::Operation>()->getOperands()->at(0)), k);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(condBound(gf));
    ASSERT_NE(c, nullptr) << "k < 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "k < 2";
  }
  ASSERT_NE(gf->getStmt<hldb::GenBlock>(), nullptr) << "inner";
  EXPECT_EQ((gf->getStmt<hldb::GenBlock>())->getName(), std::string_view("inner"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("z", gf->getStmt<hldb::GenBlock>()->getVariables()), nullptr) << "z";
}

TEST_F(GenBlockDeclItemsTest, ModuleHeaderAndBlock) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 45u) << "module m ... endmodule";

  expectPorts("m", {{"clk", vpiInput}, {"a", vpiInput}});
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 24u) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 44u) << "if (1) begin : g ... end";
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gi->getCondition());
    ASSERT_NE(c, nullptr) << "if (1)";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "if (1)";
  }
}

TEST_F(GenBlockDeclItemsTest, LetInBlock) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m_let", 0);
  ASSERT_NE(gi, nullptr) << "if (1) begin : gl ... end";
  const hldb::GenBlock *const gl = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(gl, nullptr) << "gl";
  EXPECT_EQ(gl->getName(), std::string_view("gl"));
  const hldb::LetDecl *const l = hldb::findByName<hldb::LetDecl>("inc", gl->getLetDecls());
  ASSERT_NE(l, nullptr) << "let inc(x) = x + 1;";
  EXPECT_EQ(l->getStartLine(), 50u);
}

TEST_F(GenBlockDeclItemsTest, NoSyntaxErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "the source follows the grammar";
}

TEST_F(GenBlockDeclItemsTest, CompilesWithoutErrors) {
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
