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

// IEEE 1800-2023 Sec 27.2: "A generate block is a collection of one or more module items. ...
// All other module items, including other generate constructs, are allowed in a generate block."
// Generate block g holds a net, two variables, a continuous assignment, an always_comb and an
// initial procedure, a function, a module instance and a nested if-generate. Sec 27.3: an
// instance of a generate block "creates a new level of hierarchy", so its declarations belong to
// the block, not to module m.
// Source: tests/Google/chapter-27/27.2--gen_block_items.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/return_stmt.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenBlockItemsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_block_items.hlc"}); }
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

  // The first item of type T in 'items' (Sec 37.85 lists the items of a gen scope by kind).
  template <typename T, typename C>
  static const T *firstOf(const C *items) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) return t;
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

  static const hldb::GenBlock *getBlock() {
    const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
    return (gi == nullptr) ? nullptr : gi->getStmt<hldb::GenBlock>();
  }
};

TEST_F(GenBlockItemsTest, BlockDeclaresNetAndVariables) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::Net *const n = hldb::findByName<hldb::Net>("n", g->getNets());
  ASSERT_NE(n, nullptr) << "wire n not found in generate block g";
  EXPECT_EQ(n->getNetType(), vpiWire);
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", g->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("u", g->getVariables()), nullptr);
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(hldb::findByName<hldb::Variable>("v", m->getVariables()), nullptr) << "v belongs to block g";
  EXPECT_EQ(hldb::findByName<hldb::Net>("n", m->getNets()), nullptr) << "n belongs to block g";
}

TEST_F(GenBlockItemsTest, ContAssignDrivesBlockNet) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::ContAssign *const ca = firstOf<hldb::ContAssign>(g->getContAssigns());
  ASSERT_NE(ca, nullptr) << "'assign n = 1'b0;' not found in block g";
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), hldb::findByName<hldb::Net>("n", g->getNets()));
}

TEST_F(GenBlockItemsTest, AlwaysCombAndInitialInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::Always *const al = firstOf<hldb::Always>(g->getProcesses());
  ASSERT_NE(al, nullptr) << "always_comb not found in block g";
  EXPECT_EQ(al->getAlwaysType(), vpiAlwaysComb);
  const hldb::Assignment *const a1 = al->getStmt<hldb::Assignment>();
  ASSERT_NE(a1, nullptr);
  const hldb::RefObj *const v = a1->getLhs<hldb::RefObj>();
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->getActual(), hldb::findByName<hldb::Variable>("v", g->getVariables()));
  const hldb::Initial *const in = firstOf<hldb::Initial>(g->getProcesses());
  ASSERT_NE(in, nullptr) << "initial not found in block g";
  const hldb::Assignment *const a2 = in->getStmt<hldb::Assignment>();
  ASSERT_NE(a2, nullptr);
  const hldb::RefObj *const u = a2->getLhs<hldb::RefObj>();
  ASSERT_NE(u, nullptr);
  EXPECT_EQ(u->getActual(), hldb::findByName<hldb::Variable>("u", g->getVariables()));
}

TEST_F(GenBlockItemsTest, FunctionInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::Function *const f = hldb::findByName<hldb::Function>("f", g->getTaskFuncs());
  ASSERT_NE(f, nullptr) << "function f not found in block g";
  EXPECT_TRUE(f->getAutomatic());
}

TEST_F(GenBlockItemsTest, ModuleInstanceInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::RefInstance *const ul = hldb::findByName<hldb::RefInstance>("ul", g->getRefInstances());
  ASSERT_NE(ul, nullptr) << "instance ul not found in block g";
  ASSERT_NE(ul->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = ul->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getDefName(), std::string_view("leaf"));
}

TEST_F(GenBlockItemsTest, NestedGenerateInBlock) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::GenIf *const gi = firstOf<hldb::GenIf>(g->getGenStmts());
  ASSERT_NE(gi, nullptr) << "nested 'if (1) begin : inner' not found in block g";
  const hldb::GenBlock *const inner = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(inner, nullptr);
  EXPECT_EQ(inner->getName(), std::string_view("inner"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("w", inner->getVariables()), nullptr);
}

TEST_F(GenBlockItemsTest, LeafModuleAndIfCondition) {
  EXPECT_NE(getModule("leaf"), nullptr);
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gi->getCondition());
    ASSERT_NE(c, nullptr) << "if (1)";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "if (1)";
  }

  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(gi->getStmt<hldb::GenBlock>()->getName(), std::string_view("g"));
}

TEST_F(GenBlockItemsTest, ProcessRightHandSides) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::ContAssign *const ca = firstOf<hldb::ContAssign>(g->getContAssigns());
  ASSERT_NE(ca, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(ca->getRhs());
    ASSERT_NE(c, nullptr) << "assign n = 1'b0";
    EXPECT_EQ(c->getDecompile(), std::string_view("1'b0")) << "assign n = 1'b0";
  }

  const hldb::Always *const al = firstOf<hldb::Always>(g->getProcesses());
  ASSERT_NE(al, nullptr);
  const hldb::Assignment *const a1 = al->getStmt<hldb::Assignment>();
  ASSERT_NE(a1, nullptr);
  EXPECT_EQ(rootActual(a1->getRhs()), hldb::findByName<hldb::Net>("n", g->getNets())) << "v = n";
  const hldb::Initial *const in = firstOf<hldb::Initial>(g->getProcesses());
  ASSERT_NE(in, nullptr);
  const hldb::Assignment *const a2 = in->getStmt<hldb::Assignment>();
  ASSERT_NE(a2, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(a2->getRhs());
    ASSERT_NE(c, nullptr) << "u = 1'b1";
    EXPECT_EQ(c->getDecompile(), std::string_view("1'b1")) << "u = 1'b1";
  }
}

TEST_F(GenBlockItemsTest, FunctionBodyReturnsAPlusOne) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  const hldb::Function *const f = hldb::findByName<hldb::Function>("f", g->getTaskFuncs());
  ASSERT_NE(f, nullptr);
  const hldb::IODecl *const a = hldb::findByName<hldb::IODecl>("a", f->getIODecls());
  ASSERT_NE(a, nullptr) << "int a";
  EXPECT_EQ(a->getDirection(), vpiInput);
  const hldb::ReturnStmt *const ret = f->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "return a + 1;";
  const hldb::Operation *const add = ret->getCondition<hldb::Operation>();
  ASSERT_NE(add, nullptr);
  EXPECT_EQ(add->getOpType(), vpiAddOp);
  ASSERT_NE(add->getOperands(), nullptr);
  ASSERT_EQ(add->getOperands()->size(), 2u);
  const hldb::RefObj *const ra = any_cast<hldb::RefObj>(add->getOperands()->at(0));
  ASSERT_NE(ra, nullptr);
  EXPECT_EQ(ra->getName(), std::string_view("a"));
  EXPECT_NE(ra->getActual(), nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(add->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "1";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "1";
  }
}

TEST_F(GenBlockItemsTest, CompilesWithoutErrors) {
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
