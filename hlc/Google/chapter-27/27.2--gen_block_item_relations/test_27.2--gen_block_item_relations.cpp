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

// IEEE 1800-2023 Sec 27.2: a generate block holds module items. Sec 37.85 (Generates) lists the items
// of a gen scope by kind: nets (vpiNet), processes (vpiProcess), continuous assignments
// (vpiContAssign), primitives (vpiPrimitive), instances, ... A gen scope has no vpiStmt relation.
// The block g of the loop generate below holds one item of each of these kinds, an instance of
// module sub (before elaboration, in vpiRefInstance as in a module) and a nested if-generate (in
// vpiGenStmt as in a module). Each item is listed once, in the relation of its kind.
// Source: tests/Google/chapter-27/27.2--gen_block_item_relations.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gate.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/net.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class GenBlockItemRelationsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_block_item_relations.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The loop generate construct written in module m.
  static const hldb::GenFor *getLoop() {
    const hldb::Module *const m = getModule("m");
    if ((m == nullptr) || (m->getGenStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const item : *m->getGenStmts()) {
      if (const hldb::GenFor *const loop = any_cast<hldb::GenFor>(item)) return loop;
    }
    return nullptr;
  }

  // The generate block g of the loop.
  static const hldb::GenBlock *getBlock() {
    const hldb::GenFor *const loop = getLoop();
    return (loop == nullptr) ? nullptr : loop->getStmt<hldb::GenBlock>();
  }
};

TEST_F(GenBlockItemRelationsTest, BlockOfTheLoop) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr) << "for (...) begin : g";
  EXPECT_EQ(g->getName(), std::string_view("g"));
}

// wire w;
TEST_F(GenBlockItemRelationsTest, NetInVpiNet) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  ASSERT_NE(g->getNets(), nullptr);
  ASSERT_EQ(g->getNets()->size(), 1u);
  const hldb::Net *const w = g->getNets()->at(0);
  EXPECT_EQ(w->getName(), std::string_view("w"));
  EXPECT_EQ(w->getNetType(), vpiWire);
}

// assign w = a;
TEST_F(GenBlockItemRelationsTest, ContAssignInVpiContAssign) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  ASSERT_NE(g->getContAssigns(), nullptr) << "assign w = a;";
  ASSERT_EQ(g->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = g->getContAssigns()->at(0);
  EXPECT_EQ(ca->getParent(), g);
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("w"));
  EXPECT_EQ(lhs->getActual(), hldb::findByName<hldb::Net>("w", g->getNets()));
}

// and u1 (z, w, a);
TEST_F(GenBlockItemRelationsTest, GateInVpiPrimitive) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  ASSERT_NE(g->getPrimitives(), nullptr) << "and u1 (z, w, a);";
  ASSERT_EQ(g->getPrimitives()->size(), 1u);
  const hldb::Gate *const u1 = any_cast<hldb::Gate>(g->getPrimitives()->at(0));
  ASSERT_NE(u1, nullptr) << "a gate (Sec 28.3)";
  EXPECT_EQ(u1->getName(), std::string_view("u1"));
  EXPECT_EQ(u1->getPrimType(), vpiAndPrim);
  EXPECT_EQ(u1->getParent(), g);
}

// always @(posedge clk) y <= w;
TEST_F(GenBlockItemRelationsTest, AlwaysInVpiProcess) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  ASSERT_NE(g->getProcesses(), nullptr) << "always @(posedge clk) y <= w;";
  ASSERT_EQ(g->getProcesses()->size(), 1u);
  const hldb::Always *const al = any_cast<hldb::Always>(g->getProcesses()->at(0));
  ASSERT_NE(al, nullptr);
  EXPECT_EQ(al->getAlwaysType(), vpiAlways);
  EXPECT_EQ(al->getParent(), g);
}

// sub s (.x(w));
TEST_F(GenBlockItemRelationsTest, InstanceInVpiRefInstance) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  ASSERT_NE(g->getRefInstances(), nullptr) << "sub s (.x(w));";
  ASSERT_EQ(g->getRefInstances()->size(), 1u);
  const hldb::RefInstance *const s = g->getRefInstances()->at(0);
  EXPECT_EQ(s->getName(), std::string_view("s"));
  EXPECT_EQ(s->getParent(), g);
  ASSERT_NE(s->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = s->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getDefName(), std::string_view("sub"));
}

// if (i == 0) begin : inner end
TEST_F(GenBlockItemRelationsTest, NestedGenerateInVpiGenStmt) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  ASSERT_NE(g->getGenStmts(), nullptr) << "if (i == 0) begin : inner end";
  ASSERT_EQ(g->getGenStmts()->size(), 1u);
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(g->getGenStmts()->at(0));
  ASSERT_NE(gi, nullptr);
  EXPECT_EQ(gi->getParent(), g);
  const hldb::GenBlock *const inner = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(inner, nullptr);
  EXPECT_EQ(inner->getName(), std::string_view("inner"));
}

// Sec 37.85: a gen scope lists its items by kind and has no vpiStmt relation, so no item of block g is
// listed a second time as a statement.
TEST_F(GenBlockItemRelationsTest, NoItemListedAsStatement) {
  const hldb::GenBlock *const g = getBlock();
  ASSERT_NE(g, nullptr);
  EXPECT_TRUE((g->getStmts() == nullptr) || g->getStmts()->empty());
}

// The items stay in block g, not in module m (Sec 27.3: a generate block is a level of hierarchy).
TEST_F(GenBlockItemRelationsTest, ItemsNotInModule) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(hldb::findByName<hldb::RefInstance>("s", m->getRefInstances()), nullptr) << "s belongs to block g";
  EXPECT_EQ(m->getContAssigns(), nullptr) << "assign w = a belongs to block g";
  EXPECT_EQ(m->getProcesses(), nullptr) << "the always procedure belongs to block g";
  EXPECT_EQ(m->getPrimitives(), nullptr) << "u1 belongs to block g";
}

TEST_F(GenBlockItemRelationsTest, CompilesWithoutErrors) {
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
