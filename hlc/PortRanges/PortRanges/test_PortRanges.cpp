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

// Tests for tests/PortRanges/dut.sv
//
//    1  module DFlipflop8Bit(A1, Q1, A2, Q2);
//    3  output reg [7:0] Q1;
//    4  input wire [7:0] A1;
//    6  output  [7:0] Q2;
//    7  input  [7:0] A2;
//    9  endmodule
//   12  module DFlipflop8Bit2(input [7:0] A3,
//   13                        input wire [7:0] A4,
//   14                        output [7:0] Q3,
//   15                        output reg [7:0] Q4);
//   17  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 23.2.2.1 (non-ANSI) and 23.2.2.2 (ANSI): the ports keep the order of the list of ports
//     (A1, Q1, A2, Q2 and A3, A4, Q3, Q4) with the direction of their declaration.
//   - 23.2.2.3 / 6.7 / 6.8: "reg" makes Q1 and Q4 variables; "wire" makes A1 and A4 wire nets; a port
//     with only a range and no data type or net type keyword (Q2, A2, A3, Q3) is a net of the
//     default net type wire.
//   - Every port is 8 bits wide, [7:0].
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, NonAnsiPortsInListOrder, AnsiPortsInListOrder,
//     RegPortsAreVariables, OtherPortsAreWireNets, EveryPortIs7To0.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class PortRangesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortRanges.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static void expectPorts(std::string_view module, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(module);
    ASSERT_NE(m, nullptr) << module;
    ASSERT_NE(m->getPorts(), nullptr) << module;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << module;
    for (size_t i = 0; i < ports.size(); ++i) {
      const hldb::Port *const p = m->getPorts()->at(i);
      EXPECT_EQ(p->getName(), ports[i].first) << module << " port " << i;
      EXPECT_EQ(p->getDirection(), ports[i].second) << module << "." << ports[i].first;
      EXPECT_EQ(p->getPortIndex(), static_cast<int32_t>(i)) << module << "." << ports[i].first;
    }
  }

  // What the low connection of port 'name' of 'module' refers to.
  static const hldb::Any *getPortObject(std::string_view module, std::string_view name) {
    const hldb::Module *const m = getModule(module);
    if (m == nullptr) return nullptr;
    const hldb::Port *const p = hldb::findByName<hldb::Port>(name, m->getPorts());
    return (p == nullptr) ? nullptr : hldb::getActual(p->getLowConn());
  }
};

TEST_F(PortRangesTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortRangesTest, NonAnsiPortsInListOrder) {
  expectPorts("DFlipflop8Bit", {{"A1", vpiInput}, {"Q1", vpiOutput}, {"A2", vpiInput}, {"Q2", vpiOutput}});
}

TEST_F(PortRangesTest, AnsiPortsInListOrder) {
  expectPorts("DFlipflop8Bit2", {{"A3", vpiInput}, {"A4", vpiInput}, {"Q3", vpiOutput}, {"Q4", vpiOutput}});
}

TEST_F(PortRangesTest, RegPortsAreVariables) {
  const std::pair<std::string_view, std::string_view> ports[] = {{"DFlipflop8Bit", "Q1"}, {"DFlipflop8Bit2", "Q4"}};
  for (const std::pair<std::string_view, std::string_view> &p : ports) {
    const hldb::Any *const object = getPortObject(p.first, p.second);
    ASSERT_NE(object, nullptr) << p.second;
    EXPECT_EQ(object->getAnyType(), hldb::AnyType::Variable) << p.second << " is declared reg";
  }
}

TEST_F(PortRangesTest, OtherPortsAreWireNets) {
  const std::pair<std::string_view, std::string_view> ports[] = {{"DFlipflop8Bit", "A1"},  {"DFlipflop8Bit", "Q2"},
                                                                 {"DFlipflop8Bit", "A2"},  {"DFlipflop8Bit2", "A3"},
                                                                 {"DFlipflop8Bit2", "A4"}, {"DFlipflop8Bit2", "Q3"}};
  for (const std::pair<std::string_view, std::string_view> &p : ports) {
    const hldb::Net *const net = any_cast<hldb::Net>(getPortObject(p.first, p.second));
    ASSERT_NE(net, nullptr) << p.second << " is a net";
    EXPECT_EQ(net->getNetType(), vpiWire) << p.second;
  }
}

TEST_F(PortRangesTest, EveryPortIs7To0) {
  for (std::string_view module : {"DFlipflop8Bit", "DFlipflop8Bit2"}) {
    const hldb::Module *const m = getModule(module);
    ASSERT_NE(m, nullptr) << module;
    ASSERT_NE(m->getPorts(), nullptr) << module;
    for (const hldb::Port *const p : *m->getPorts()) {
      const hldb::Any *const object = hldb::getActual(p->getLowConn());
      ASSERT_NE(object, nullptr) << p->getName();
      const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(object);
      ASSERT_NE(ts, nullptr) << p->getName();
      ASSERT_NE(ts->getRanges(), nullptr) << p->getName();
      ASSERT_EQ(ts->getRanges()->size(), 1u) << p->getName();
      const hldb::Constant *const l = any_cast<hldb::Constant>(ts->getRanges()->at(0)->getLeftExpr());
      const hldb::Constant *const r = any_cast<hldb::Constant>(ts->getRanges()->at(0)->getRightExpr());
      ASSERT_NE(l, nullptr) << p->getName();
      ASSERT_NE(r, nullptr) << p->getName();
      EXPECT_EQ(l->getDecompile(), std::string_view("7")) << p->getName();
      EXPECT_EQ(r->getDecompile(), std::string_view("0")) << p->getName();
    }
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
