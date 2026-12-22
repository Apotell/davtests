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

// Tests for tests/YosysTestSuite/arch/ice40/rom.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a ROM written as a case statement that assigns an output net.
// Checked:
//   - data has no other declaration, so it is a net (23.2.2.3), and a procedural assignment shall not assign a net
//     (10.4): IllegalWireLhs at each of the seven case items, lines 9 to 15
//   - The ports data (output) and addr (input), in list order, both nets of 4 and 5 bits
//   - The always procedure holds a case statement with six items and a default item (12.5)
//
// Source under test (line numbers match the .v file):
//    1  /*
//    2  Example from: https://www.latticesemi.com/-/media/LatticeSemi/Documents/UserManuals/EI/iCEcube201701UserGu ...
//    3  */
//    4  module top(data, addr);
//    5  output [3:0] data;
//    6  input [4:0] addr;
//    7  always @(addr) begin
//    8  case (addr)
//    9  0 : data = 'h4;
//   10  1 : data = 'h9;
//   11  2 : data = 'h1;
//   12  15 : data = 'h8;
//   13  16 : data = 'h1;
//   14  17 : data = 'h0;
//   15  default : data = 'h0;
//   16  endcase
//   17  end
//   18  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/case_stmt.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class Ice40RomTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "rom.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 10.4: lines 9-15, '... : data = ...;' -- data is a net.
TEST_F(Ice40RomTest, ReportsIllegalWireLhs) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"data", 9, 5},  {"data", 10, 5}, {"data", 11, 5},  {"data", 12, 6},
      {"data", 13, 6}, {"data", 14, 6}, {"data", 15, 11},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::IllegalWireLhs, e.m_name, e.m_line, e.m_column), nullptr)
        << "10.4: a procedural assignment shall not assign the net data (line " << e.m_line << ")";
  }
}

// 23.2.2.1: line 4, 'module top(data, addr);'
TEST_F(Ice40RomTest, Ports) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"data", vpiOutput},
      {"addr", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.2.2.3: lines 5-6, 'output [3:0] data; input [4:0] addr;' -- no data type, so nets.
TEST_F(Ice40RomTest, DataAndAddrAreNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: data is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data", module->getVariables()), nullptr)
        << "6.5: data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 5u) << "6.9.1: addr is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr", module->getVariables()), nullptr)
        << "6.5: addr is a net, not a variable";
  }
}

// 12.5: lines 8-16, a case statement with six items and a default item.
TEST_F(Ice40RomTest, CaseWithSevenItems) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr);
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: 'always @(addr)' has an event control";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds the case statement";
  ASSERT_EQ(block->getStmts()->at(0)->getAnyType(), hldb::AnyType::CaseStmt) << "12.5: a case statement";
  const hldb::CaseStmt *const selection = static_cast<const hldb::CaseStmt *>(block->getStmts()->at(0));
  ASSERT_NE(selection->getCaseItems(), nullptr);
  EXPECT_EQ(selection->getCaseItems()->size(), 7u) << "12.5: six items and the default item";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
