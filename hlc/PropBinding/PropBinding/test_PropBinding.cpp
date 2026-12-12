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

// Tests for tests/PropBinding/dut.sv
//
//    3  module clock_divider_assertions (
//    4      input clk,
//    5      input reset,
//    6      input clk_out
//    7  );
//   10      property p_reset;
//   11          @(posedge clk)
//   12          reset |-> ##1 !clk_out;  // clk_out should be low if counter is reset
//   13      endproperty
//   16      assert property (p_reset);
//   18  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 23.2.2.2: clk, reset and clk_out are scalar input wires.
//   - 16.12: p_reset is a named property without arguments; @(posedge clk) is its clocking event and
//     the property expression is the overlapped implication (|->) of reset and ##1 !clk_out
//     (16.7: ##1 is a cycle delay of one).
//   - 23.9: clk, reset and clk_out inside the property bind to the module's port nets.
//   - 16.14.1: "assert property (p_reset);" is a concurrent assertion; p_reset is an instance of
//     the named property (16.12), so it binds to the declaration.
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, PortsAreInputWires, ClockingEventIsPosedgeOfPortClk,
//     ExpressionIsOverlappedImplicationOnPorts, AssertionInstantiatesPReset.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assert_stmt.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PropBindingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PropBinding.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule() {
    return hldb::findByDefName<hldb::Module>("clock_divider_assertions", m_design->getAllModules());
  }

  static const hldb::Net *getNet(std::string_view name) {
    const hldb::Module *const m = getModule();
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Net>(name, m->getNets());
  }

  static const hldb::PropertyDecl *getPReset() {
    const hldb::Module *const m = getModule();
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::PropertyDecl>("p_reset", m->getPropertyDecls());
  }
};

TEST_F(PropBindingTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PropBindingTest, PortsAreInputWires) {
  const hldb::Module *const m = getModule();
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getPorts(), nullptr);
  ASSERT_EQ(m->getPorts()->size(), 3u);
  const std::string_view names[] = {"clk", "reset", "clk_out"};
  for (size_t i = 0; i < 3; ++i) {
    const hldb::Port *const p = m->getPorts()->at(i);
    EXPECT_EQ(p->getName(), names[i]);
    EXPECT_EQ(p->getDirection(), vpiInput) << names[i];
    const hldb::Net *const net = getNet(names[i]);
    ASSERT_NE(net, nullptr) << names[i];
    EXPECT_EQ(net->getNetType(), vpiWire) << names[i];
    EXPECT_EQ(hldb::getActual(p->getLowConn()), net) << names[i];
  }
}

TEST_F(PropBindingTest, ClockingEventIsPosedgeOfPortClk) {
  const hldb::PropertyDecl *const p = getPReset();
  ASSERT_NE(p, nullptr);
  EXPECT_TRUE((p->getPropFormalDecls() == nullptr) || p->getPropFormalDecls()->empty()) << "no arguments";
  ASSERT_NE(p->getPropertySpec(), nullptr);
  const hldb::Operation *const clk = any_cast<hldb::Operation>(p->getPropertySpec()->getClockingEvent());
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(clk->getOpType(), vpiPosedgeOp);
  ASSERT_NE(clk->getOperands(), nullptr);
  ASSERT_EQ(clk->getOperands()->size(), 1u);
  EXPECT_EQ(hldb::getActual(clk->getOperands()->at(0)), getNet("clk"));
}

TEST_F(PropBindingTest, ExpressionIsOverlappedImplicationOnPorts) {
  const hldb::PropertyDecl *const p = getPReset();
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getPropertySpec(), nullptr);
  const hldb::Operation *const imply = any_cast<hldb::Operation>(p->getPropertySpec()->getPropertyExpr());
  ASSERT_NE(imply, nullptr);
  EXPECT_EQ(imply->getOpType(), vpiOverlapImplyOp);
  ASSERT_NE(imply->getOperands(), nullptr);
  ASSERT_EQ(imply->getOperands()->size(), 2u);
  EXPECT_EQ(hldb::getActual(imply->getOperands()->at(0)), getNet("reset"));

  const hldb::Operation *const delay = any_cast<hldb::Operation>(imply->getOperands()->at(1));
  ASSERT_NE(delay, nullptr) << "##1 !clk_out";
  EXPECT_EQ(delay->getOpType(), vpiUnaryCycleDelayOp);
  ASSERT_NE(delay->getOperands(), nullptr);
  bool hasOne = false;
  const hldb::Operation *notOp = nullptr;
  for (const hldb::Any *const operand : *delay->getOperands()) {
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(operand)) {
      if (c->getDecompile() == std::string_view("1")) hasOne = true;
    }
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(operand)) notOp = op;
  }
  EXPECT_TRUE(hasOne) << "##1";
  ASSERT_NE(notOp, nullptr) << "!clk_out";
  EXPECT_EQ(notOp->getOpType(), vpiNotOp);
  ASSERT_NE(notOp->getOperands(), nullptr);
  ASSERT_EQ(notOp->getOperands()->size(), 1u);
  EXPECT_EQ(hldb::getActual(notOp->getOperands()->at(0)), getNet("clk_out"));
}

TEST_F(PropBindingTest, AssertionInstantiatesPReset) {
  const hldb::Module *const m = getModule();
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(m->getConcurrentAssertions()->size(), 1u);
  const hldb::Assert *const a = any_cast<hldb::Assert>(m->getConcurrentAssertions()->at(0));
  ASSERT_NE(a, nullptr) << "assert property";
  const hldb::PropertySpec *const spec = any_cast<hldb::PropertySpec>(a->getProperty());
  ASSERT_NE(spec, nullptr);
  const hldb::PropertyInst *const inst = any_cast<hldb::PropertyInst>(spec->getPropertyExpr());
  ASSERT_NE(inst, nullptr) << "p_reset is an instance of the named property";
  EXPECT_EQ(inst->getName(), std::string_view("p_reset"));
  ASSERT_NE(getPReset(), nullptr);
  EXPECT_EQ(inst->getPropertyDecl(), getPReset());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
