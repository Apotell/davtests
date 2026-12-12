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

// Tests for tests/IfElseIf/test1/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (module definitions, RefInstance for instances, generate constructs as written).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - axi: parameter j = 6 and parameter LOG_MASTER = 5 (not local)
//   - The generate region holds an if / else if / else chain (27.5: an else holding only a
//     conditional generate construct continues the chain):
//     if (j == 0) -> block LAST_NODE; else if (j < LOG_MASTER - 1) -> block MIDDLE_NODES;
//     else -> block LEAF_NODES
//   - The instance 'GOOD good' sits in block LEAF_NODES; the two other blocks hold no instance
//   - No errors: the whole file is legal
// Not checked:
//   - That block LEAF_NODES is the one selected for j = 6 (needs elaboration)
//
// Source under test (line numbers match the .sv file):
//   1  module GOOD();
//   2  endmodule
//   3
//   4  module axi();
//   5
//   6      parameter j = 6;
//   7      parameter LOG_MASTER      = 5;
//   8
//   9      generate
//  10
//  11        if (j == 0 )  begin : LAST_NODE
//  12
//  13        end else if ( j < LOG_MASTER - 1)  begin : MIDDLE_NODES // START of MIDDLE LEVELS Nodes
//  14
//  15            end
//  16            else begin : LEAF_NODES  // START of FIRST LEVEL Nodes (LEAF)
//  17               GOOD good();
//  18            end
//  19      endgenerate
//  20
//  21  endmodule
//  22

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class IfElseIf1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IfElseIf1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Net *getNet(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Net>(name, hldb::getNets(scope));
  }

  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  static const hldb::Parameter *getParam(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Parameter>(name, hldb::getParameters(scope));
  }

  static const hldb::RefInstance *getInst(const hldb::Module *mod, std::string_view name) {
    return (mod == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, mod->getRefInstances());
  }

  // Name of the module an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return {};
    return hldb::getDefName(inst->getTypespec()->getActual());
  }

  // Strips selects and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // The statements of a begin-end block or a generate region; for a generate block, its nested generate
  // constructs (vpiGenStmt; IEEE 1800-2023 Sec 37.85 lists its other items by kind).
  static const hldb::AnyCollection *getBlockItems(const hldb::Any *block) {
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(block)) return b->getStmts();
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(block)) return r->getStmts();
    return nullptr;
  }

  // First generate statement of type T among 'items', looking through generate regions.
  template <typename T>
  static const T *findGenerate(const hldb::AnyCollection *items) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) return t;
      if (item->getAnyType() == hldb::AnyType::GenRegion) {
        if (const T *const t = findGenerate<T>(getBlockItems(item))) return t;
      }
    }
    return nullptr;
  }

  // Every instance found in 'item', including nested blocks and generate constructs.
  static void collectInstances(const hldb::Any *item, std::vector<const hldb::RefInstance *> *out) {
    if (item == nullptr) return;
    if (const hldb::RefInstance *const ri = any_cast<hldb::RefInstance>(item)) {
      out->emplace_back(ri);
      return;
    }
    if (const hldb::GenIfElse *const g = any_cast<hldb::GenIfElse>(item)) {
      collectInstances(g->getStmt(), out);
      collectInstances(g->getElseStmt(), out);
      return;
    }
    if (const hldb::GenIf *const g = any_cast<hldb::GenIf>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenFor *const g = any_cast<hldb::GenFor>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) out->emplace_back(ri);
      }
    }
    if (const hldb::AnyCollection *const items = getBlockItems(item)) {
      for (const hldb::Any *const i : *items) collectInstances(i, out);
    }
  }

  // The expression connected at position 'index' of a positional instance (vpiHighConn).
  static const hldb::Any *getArg(const hldb::RefInstance *inst, size_t index) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr) || (index >= inst->getArguments()->size())) {
      return nullptr;
    }
    return inst->getArguments()->at(index)->getHighConn();
  }

  // Left/right bounds of a range, as written.
  static void expectRange(const hldb::Range *r, std::string_view left, std::string_view right, std::string_view what) {
    ASSERT_NE(r, nullptr) << what;
    const hldb::Constant *const l = any_cast<hldb::Constant>(r->getLeftExpr());
    const hldb::Constant *const rt = any_cast<hldb::Constant>(r->getRightExpr());
    ASSERT_NE(l, nullptr) << what << ": left bound";
    ASSERT_NE(rt, nullptr) << what << ": right bound";
    EXPECT_EQ(l->getDecompile(), left) << what;
    EXPECT_EQ(rt->getDecompile(), right) << what;
  }

  // True when an event of one of 'codes' is reported on a line in [first, last].
  bool anyEvent(std::initializer_list<uint32_t> codes, uint32_t first, uint32_t last) {
    for (const uint32_t code : codes) {
      for (uint32_t line = first; line <= last; ++line) {
        if (!findEvents(code, line).empty()) return true;
      }
    }
    return false;
  }
};

TEST_F(IfElseIf1Test, Parameters) {
  const hldb::Module *const axi = getModule("axi");
  ASSERT_NE(axi, nullptr);
  const std::pair<const char *, const char *> params[] = {{"j", "6"}, {"LOG_MASTER", "5"}};
  for (const std::pair<const char *, const char *> &p : params) {
    const hldb::Parameter *const prm = getParam(axi, p.first);
    ASSERT_NE(prm, nullptr) << p.first;
    EXPECT_FALSE(prm->getLocalParam()) << p.first;
    const hldb::Constant *const c = any_cast<hldb::Constant>(prm->getExpr());
    ASSERT_NE(c, nullptr) << p.first;
    EXPECT_EQ(c->getDecompile(), std::string_view(p.second)) << p.first;
  }
}

// if (j == 0) begin : LAST_NODE ... end else if (j < LOG_MASTER - 1) begin : MIDDLE_NODES ... end
// else begin : LEAF_NODES ... end
TEST_F(IfElseIf1Test, IfElseIfChain) {
  const hldb::Module *const axi = getModule("axi");
  ASSERT_NE(axi, nullptr);
  const hldb::GenIfElse *const first = findGenerate<hldb::GenIfElse>(axi->getGenStmts());
  ASSERT_NE(first, nullptr) << "if/else generate construct";
  const hldb::Operation *const eq = any_cast<hldb::Operation>(first->getCondition());
  ASSERT_NE(eq, nullptr) << "j == 0";
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(first->getStmt(), nullptr);
  EXPECT_EQ(first->getStmt()->getName(), std::string_view("LAST_NODE"));
  const hldb::GenIfElse *second = any_cast<hldb::GenIfElse>(first->getElseStmt());
  if (second == nullptr) second = findGenerate<hldb::GenIfElse>(getBlockItems(first->getElseStmt()));
  ASSERT_NE(second, nullptr) << "else if (j < LOG_MASTER - 1)";
  const hldb::Operation *const lt = any_cast<hldb::Operation>(second->getCondition());
  ASSERT_NE(lt, nullptr) << "j < LOG_MASTER - 1";
  EXPECT_EQ(lt->getOpType(), vpiLtOp);
  ASSERT_NE(second->getStmt(), nullptr);
  ASSERT_NE(second->getElseStmt(), nullptr);
  EXPECT_EQ(second->getStmt()->getName(), std::string_view("MIDDLE_NODES"));
  EXPECT_EQ(second->getElseStmt()->getName(), std::string_view("LEAF_NODES"));
  const std::pair<const hldb::Any *, const char *> blocks[] = {
      {first->getStmt(), "LAST_NODE"}, {second->getStmt(), "MIDDLE_NODES"}, {second->getElseStmt(), "LEAF_NODES"}};
  for (const std::pair<const hldb::Any *, const char *> &b : blocks) {
    std::vector<const hldb::RefInstance *> insts;
    collectInstances(b.first, &insts);
    if (std::string_view(b.second) == "LEAF_NODES") {
      ASSERT_EQ(insts.size(), 1u) << b.second << " holds 'GOOD good'";
      EXPECT_EQ(insts[0]->getName(), std::string_view("good"));
      EXPECT_EQ(getInstDefName(insts[0]), std::string_view("GOOD"));
    } else {
      EXPECT_TRUE(insts.empty()) << b.second << " holds no instance";
    }
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfElseIf1Test, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
