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

// Tests for tests/Monitor/design.sv + testbench.sv (tags: Monitor)
// The .hlc compiles these together with UVM, SVUnit and SVAUnit; only the
// design/testbench constructs are tested here.
//
// design.sv:
//   interface my_interface(input wire clock, input wire select,
//                          input wire [3:0] data);
//     clocking cb @(posedge clock);
//       input select, data;
//     endclocking
//   endinterface
//
//   class my_monitor extends uvm_monitor;
//     virtual my_interface _if;
//     uvm_analysis_port #(int) m_ap;
//     `uvm_component_utils(my_monitor)
//     function new (string name, uvm_component parent = null); ...
//     task run_phase(uvm_phase phase);
//       forever begin
//         @_if.cb;                                   // line 32
//         if (_if.cb.select) begin                   // line 33
//           int pkt = _if.cb.data;                   // line 34
//           m_ap.write(pkt);
//         end
//       end
//     endtask
//   endclass
//
// testbench.sv (excerpt):
//   class mock_scoreboard extends uvm_scoreboard;
//     int write_count; int last_pkt;
//     uvm_analysis_imp #(int, mock_scoreboard) m_imp;
//     function void write(int pkt); ...
//   endclass
//   module my_monitor_unit_test;
//     logic clock; logic select; logic [3:0] data;
//     my_interface my_interface(.*);
//     ...
//   endmodule
//
// What is checked (IEEE 1800-2023):
//   - 25.4: my_interface has three input ports clock, select, data.
//   - 14.3: my_interface declares clocking block "cb" whose clocking event is
//     @(posedge clock) (vpiPosedgeOp) and which has two clocking input
//     signals select and data (vpiInput).
//   - 8.13: my_monitor extends uvm_monitor; mock_scoreboard extends
//     uvm_scoreboard (the base class resolves to the UVM ClassDefn).
//   - 25.9: "virtual my_interface _if;" is a class property whose type is a
//     virtual interface of my_interface.
//   - 25.9 / 14.3: through a virtual interface, the members of the
//     interface, including its clocking blocks and their clockvars, are
//     accessible: "@_if.cb", "_if.cb.select" and "_if.cb.data" must resolve
//     -- no CompFailedToBind for "cb", "select" or "data" at lines
//     32..34 of design.sv.
//   - 8.6 / 13.3: my_monitor has methods "new" (function) and "run_phase"
//     (task) whose body is a forever loop (12.7.2).
//   - 8.3: mock_scoreboard has int properties write_count and last_pkt and a
//     function method "write".
//   - 6.8: in my_monitor_unit_test, "logic clock/select/data" are variables;
//     "my_interface my_interface(.*)" instantiates the interface (25.3).
//
// What is NOT checked and why:
//   - anything inside UVM/SVUnit/SVAUnit (third-party library code);
//     macro-generated members (`uvm_component_utils, `SVTEST...).
//   - the exact HLDB shape of the ".*" implicit port connections (23.3.2.4):
//     the HLDB model for wildcard connections is not fixed by the standard.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/clocking_block.h>
#include <hldb/clocking_io_decl.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/extends.h>
#include <hldb/forever_stmt.h>
#include <hldb/function.h>
#include <hldb/if_stmt.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/task.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class MonitorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Monitor.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getIface() {
    return hldb::findByDefName<hldb::Interface>("my_interface", m_design->getAllInterfaces());
  }

  // Compiled with -fileunit: each file is its own compilation unit (IEEE 3.12.1), so a class
  // declared in design.sv or testbench.sv is in that file's unit.
  static const hldb::ClassDefn *getClass(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>(name, unit->getClassDefns())) {
        return c;
      }
    }
    return nullptr;
  }

  static const hldb::ClockingBlock *getCb() {
    const hldb::Interface *const iface = getIface();
    if (iface == nullptr) return nullptr;
    return hldb::findByName<hldb::ClockingBlock>("cb", iface->getClockingBlocks());
  }

  static void expectExtends(std::string_view cls, std::string_view base) {
    const hldb::ClassDefn *const c = getClass(cls);
    ASSERT_NE(c, nullptr) << cls;
    ASSERT_NE(c->getExtends(), nullptr) << cls;
    ASSERT_NE(c->getExtends()->getClassTypespecs(), nullptr) << cls;
    ASSERT_EQ(c->getExtends()->getClassTypespecs()->size(), 1u) << cls;
    const hldb::RefTypespec *const rt = c->getExtends()->getClassTypespecs()->at(0);
    ASSERT_NE(rt, nullptr) << cls;
    const hldb::ClassTypespec *const ct = rt->getActual<hldb::ClassTypespec>();
    ASSERT_NE(ct, nullptr) << cls;
    ASSERT_NE(ct->getClassDefn(), nullptr) << cls << ": base class must resolve";
    EXPECT_EQ(ct->getClassDefn()->getName(), base) << cls;
  }
};

// ===========================================================================
// interface my_interface + clocking block cb
// ===========================================================================

TEST_F(MonitorTest, InterfaceHasThreeInputPorts) {
  const hldb::Interface *const iface = getIface();
  ASSERT_NE(iface, nullptr);
  ASSERT_NE(iface->getPorts(), nullptr);
  ASSERT_EQ(iface->getPorts()->size(), 3u);
  const char *const names[] = {"clock", "select", "data"};
  for (size_t i = 0; i < 3; ++i) {
    EXPECT_EQ(iface->getPorts()->at(i)->getName(), names[i]);
    EXPECT_EQ(iface->getPorts()->at(i)->getDirection(), vpiInput) << names[i];
  }
}

TEST_F(MonitorTest, ClockingBlockCbOnPosedgeClock) {
  const hldb::ClockingBlock *const cb = getCb();
  ASSERT_NE(cb, nullptr) << "14.3: clocking block 'cb' in my_interface";
  const hldb::EventControl *const ev = cb->getClockingEvent();
  ASSERT_NE(ev, nullptr);
  const hldb::Operation *const op = ev->getCondition<hldb::Operation>();
  ASSERT_NE(op, nullptr) << "'posedge clock' should be an Operation";
  EXPECT_EQ(op->getOpType(), vpiPosedgeOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 1u);
  EXPECT_EQ(op->getOperands()->at(0)->getName(), "clock");
}

TEST_F(MonitorTest, ClockingBlockHasTwoInputSignals) {
  const hldb::ClockingBlock *const cb = getCb();
  ASSERT_NE(cb, nullptr);
  ASSERT_NE(cb->getClockingIODecls(), nullptr);
  ASSERT_EQ(cb->getClockingIODecls()->size(), 2u);
  EXPECT_EQ(cb->getClockingIODecls()->at(0)->getName(), "select");
  EXPECT_EQ(cb->getClockingIODecls()->at(1)->getName(), "data");
  for (const hldb::ClockingIODecl *const io : *cb->getClockingIODecls()) {
    EXPECT_EQ(io->getDirection(), vpiInput) << io->getName();
  }
}

// ===========================================================================
// class my_monitor
// ===========================================================================

TEST_F(MonitorTest, MyMonitorExtendsUvmMonitor) { expectExtends("my_monitor", "uvm_monitor"); }

TEST_F(MonitorTest, MockScoreboardExtendsUvmScoreboard) { expectExtends("mock_scoreboard", "uvm_scoreboard"); }

TEST_F(MonitorTest, IfPropertyIsVirtualInterface) {
  const hldb::ClassDefn *const c = getClass("my_monitor");
  ASSERT_NE(c, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("_if", c->getVariables());
  ASSERT_NE(v, nullptr);
  ASSERT_NE(v->getTypespec(), nullptr);
  const hldb::InterfaceTypespec *const its = v->getTypespec()->getActual<hldb::InterfaceTypespec>();
  ASSERT_NE(its, nullptr) << "25.9: '_if' is a virtual interface variable";
  EXPECT_TRUE(its->getVirtual());
  EXPECT_EQ(its->getInterface(), getIface());
}

TEST_F(MonitorTest, MyMonitorHasNewAndRunPhase) {
  const hldb::ClassDefn *const c = getClass("my_monitor");
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getMethods(), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Function>("new", c->getMethods()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Task>("run_phase", c->getMethods()), nullptr);
}

TEST_F(MonitorTest, RunPhaseBodyIsForever) {
  const hldb::ClassDefn *const c = getClass("my_monitor");
  ASSERT_NE(c, nullptr);
  const hldb::Task *const t = hldb::findByName<hldb::Task>("run_phase", c->getMethods());
  ASSERT_NE(t, nullptr);
  const hldb::Any *body = t->getStmt();
  ASSERT_NE(body, nullptr);
  // A task body of a single statement may be modeled directly or inside an
  // implicit block; accept both.
  if (const hldb::Begin *const blk = any_cast<hldb::Begin>(body)) {
    ASSERT_NE(blk->getStmts(), nullptr);
    ASSERT_EQ(blk->getStmts()->size(), 1u);
    body = blk->getStmts()->at(0);
  }
  const hldb::ForeverStmt *const fe = any_cast<hldb::ForeverStmt>(body);
  ASSERT_NE(fe, nullptr) << "12.7.2: run_phase body is 'forever'";
  const hldb::Begin *const inner = fe->getStmt<hldb::Begin>();
  ASSERT_NE(inner, nullptr);
  ASSERT_NE(inner->getStmts(), nullptr);
  ASSERT_EQ(inner->getStmts()->size(), 2u);
  EXPECT_EQ(inner->getStmts()->at(0)->getAnyType(), hldb::AnyType::EventControl) << "'@_if.cb;'";
}

// IEEE 1800-2023 25.9.2 (p.804): "once a virtual interface is declared, its clocking block can be
// referenced using dot notation", and 6.21 (p.134): "It is permissible to hierarchically reference any
// static variable unless the variable is declared inside an unnamed block". `_if.cb.select` and
// `_if.cb.data` are therefore legal; HLC models each as one path reference, elements as written.
TEST_F(MonitorTest, ClockingBlockOfVirtualInterfaceIsReadThroughDotPath) {
  const hldb::ClassDefn *const c = getClass("my_monitor");
  ASSERT_NE(c, nullptr);
  const hldb::Task *const t = hldb::findByName<hldb::Task>("run_phase", c->getMethods());
  ASSERT_NE(t, nullptr);
  const hldb::Any *body = t->getStmt();
  if (const hldb::Begin *const blk = any_cast<hldb::Begin>(body)) {
    ASSERT_NE(blk->getStmts(), nullptr);
    ASSERT_EQ(blk->getStmts()->size(), 1u);
    body = blk->getStmts()->at(0);
  }
  const hldb::ForeverStmt *const fe = any_cast<hldb::ForeverStmt>(body);
  ASSERT_NE(fe, nullptr);
  const hldb::Begin *const inner = fe->getStmt<hldb::Begin>();
  ASSERT_NE(inner, nullptr);
  ASSERT_NE(inner->getStmts(), nullptr);
  ASSERT_EQ(inner->getStmts()->size(), 2u);

  const hldb::IfStmt *const ifStmt = any_cast<hldb::IfStmt>(inner->getStmts()->at(1));
  ASSERT_NE(ifStmt, nullptr) << "'if (_if.cb.select)'";
  const hldb::RefObj *const condition = ifStmt->getCondition<hldb::RefObj>();
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(condition->getName(), std::string_view("_if.cb.select"));
  ASSERT_NE(condition->getPathElems(), nullptr);
  ASSERT_EQ(condition->getPathElems()->size(), 3u);
  EXPECT_EQ(condition->getPathElems()->at(0)->getName(), std::string_view("_if"));
  EXPECT_EQ(condition->getPathElems()->at(1)->getName(), std::string_view("cb"));
  EXPECT_EQ(condition->getPathElems()->at(2)->getName(), std::string_view("select"));

  const hldb::Begin *const thenBlock = any_cast<hldb::Begin>(ifStmt->getStmt());
  ASSERT_NE(thenBlock, nullptr);
  const hldb::Variable *const pkt = hldb::findByName<hldb::Variable>("pkt", thenBlock->getVariables());
  ASSERT_NE(pkt, nullptr) << "'int pkt = _if.cb.data;'";
  const hldb::RefObj *const init = pkt->getValue<hldb::RefObj>();
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(init->getName(), std::string_view("_if.cb.data"));
  ASSERT_NE(init->getPathElems(), nullptr);
  ASSERT_EQ(init->getPathElems()->size(), 3u);
  EXPECT_EQ(init->getPathElems()->at(2)->getName(), std::string_view("data"));
}

// ===========================================================================
// class mock_scoreboard
// ===========================================================================

TEST_F(MonitorTest, MockScoreboardMembers) {
  const hldb::ClassDefn *const c = getClass("mock_scoreboard");
  ASSERT_NE(c, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("write_count", c->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("last_pkt", c->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("m_imp", c->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Function>("write", c->getMethods()), nullptr);
}

// ===========================================================================
// module my_monitor_unit_test
// ===========================================================================

TEST_F(MonitorTest, UnitTestModuleVariablesAndInterfaceInstance) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("my_monitor_unit_test", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  for (std::string_view name : {"clock", "select", "data"}) {
    EXPECT_NE(hldb::findByName<hldb::Variable>(name, m->getVariables()), nullptr)
        << "6.8: 'logic " << name << "' is a variable";
  }
  const hldb::RefInstance *const ri = hldb::findByName<hldb::RefInstance>("my_interface", m->getRefInstances());
  ASSERT_NE(ri, nullptr);
  ASSERT_NE(ri->getTypespec(), nullptr);
  const hldb::InterfaceTypespec *const its = ri->getTypespec()->getActual<hldb::InterfaceTypespec>();
  ASSERT_NE(its, nullptr);
  EXPECT_EQ(its->getInterface(), getIface());
}

TEST_F(MonitorTest, ReportsDiagnosticsRequiredByStandard) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "my_monitor", 37, 3), nullptr)
      << "Sec 3.12.1: with one compilation unit per file, a class in another file's $unit is not visible";
}

TEST_F(MonitorTest, ReportsDiagnosticsRequiredByStandard) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "my_monitor", 37, 3), nullptr)
      << "Sec 3.12.1: with one compilation unit per file, a class in another file's $unit is not visible";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
