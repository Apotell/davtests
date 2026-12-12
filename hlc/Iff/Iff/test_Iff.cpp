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

// Tests for tests/Iff/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (module definitions, RefInstance for instances, generate constructs as written).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - clk, en, a are wire nets declared with a net declaration assignment (= 0): vpiNetDeclAssign
//     is TRUE on each net (10.3.1, 37.17)
//   - y is a variable (reg)
//   - The always procedure's event control is 'posedge clk iff en == 1' (9.4.2.3): the posedge
//     edge on clk, qualified by an iff operation (vpiIffOp) whose operand is the guard 'en == 1'
//   - The controlled statement is the nonblocking assignment y <= a
//   - No errors: the whole file is legal
// Not checked:
//   - Run-time behavior of the iff guard
//
// Source under test (line numbers match the .sv file):
//   1  module block_tb ();
//   2  	wire clk = 0;
//   3  	wire en = 0;
//   4  	wire a = 0;
//   5  	reg y;
//   6  	always @(posedge clk iff en == 1)
//   7            y <= a;
//   8  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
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
#include <hldb/process_stmt.h>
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

class IffTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Iff.hlc"}); }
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

TEST_F(IffTest, Declarations) {
  const hldb::Module *const m = getModule("block_tb");
  ASSERT_NE(m, nullptr);
  for (const char *const name : {"clk", "en", "a"}) {
    const hldb::Net *const n = getNet(m, name);
    ASSERT_NE(n, nullptr) << name;
    EXPECT_EQ(n->getNetType(), vpiWire) << name;
  }
  EXPECT_NE(getVar(m, "y"), nullptr) << "reg y is a variable";
  for (const char *const name : {"clk", "en", "a"}) {
    const hldb::Net *const n = getNet(m, name);
    ASSERT_NE(n, nullptr) << name;
    EXPECT_TRUE(n->getNetDeclAssign()) << name << " = 0 is a net declaration assignment";
  }
}

// always @(posedge clk iff en == 1) y <= a;
TEST_F(IffTest, IffEventControl) {
  const hldb::Module *const m = getModule("block_tb");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u);
  const hldb::Process *const proc = m->getProcesses()->at(0);
  EXPECT_EQ(proc->getAnyType(), hldb::AnyType::Always);
  const hldb::EventControl *const ec = any_cast<hldb::EventControl>(proc->getStmt());
  ASSERT_NE(ec, nullptr) << "@(...) event control";
  // The qualified edge is the condition: posedge with the operands clk and the iff guard.
  const hldb::Operation *const edge = any_cast<hldb::Operation>(ec->getCondition());
  ASSERT_NE(edge, nullptr) << "posedge clk iff en == 1";
  EXPECT_EQ(edge->getOpType(), vpiPosedgeOp);
  ASSERT_NE(edge->getOperands(), nullptr);
  ASSERT_EQ(edge->getOperands()->size(), 2u) << "the clock and the iff guard";
  EXPECT_EQ(getRootActual(edge->getOperands()->at(0)), getNet(m, "clk")) << "posedge clk";
  const hldb::Operation *const iff = any_cast<hldb::Operation>(edge->getOperands()->at(1));
  ASSERT_NE(iff, nullptr) << "iff guard";
  EXPECT_EQ(iff->getOpType(), vpiIffOp);
  ASSERT_NE(iff->getOperands(), nullptr);
  ASSERT_EQ(iff->getOperands()->size(), 1u);
  const hldb::Operation *const guard = any_cast<hldb::Operation>(iff->getOperands()->at(0));
  ASSERT_NE(guard, nullptr) << "en == 1";
  EXPECT_EQ(guard->getOpType(), vpiEqOp);
  ASSERT_NE(guard->getOperands(), nullptr);
  ASSERT_EQ(guard->getOperands()->size(), 2u);
  EXPECT_EQ(getRootActual(guard->getOperands()->at(0)), getNet(m, "en")) << "en";
  const hldb::Assignment *const asg = any_cast<hldb::Assignment>(ec->getStmt());
  ASSERT_NE(asg, nullptr) << "y <= a";
  EXPECT_FALSE(asg->getBlocking()) << "<= is a nonblocking assignment";
  EXPECT_EQ(getRootActual(asg->getLhs()), getVar(m, "y"));
  EXPECT_EQ(getRootActual(asg->getRhs()), getNet(m, "a"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IffTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
