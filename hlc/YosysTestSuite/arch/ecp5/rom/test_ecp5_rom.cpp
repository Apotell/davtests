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

// A ROM written as a case statement that assigns an output net (IEEE 1800-2023 Sec 10.4, Sec 12.5):
//
//   module top(data, addr);
//     output [3:0] data; input [4:0] addr;
//     always @(addr) begin
//       case (addr)
//         0 : data = 'h4; 1 : data = 'h9; 2 : data = 'h1; 15 : data = 'h8; 16 : data = 'h1; 17 : data = 'h0;
//         default : data = 'h0;
//       endcase
//     end
//   endmodule
//
// data has no other declaration, so it is a net (Sec 23.2.2.1); a procedural assignment shall not have
// a net as its lhs (Sec 10.4):
// - IllegalWireLhs for data at lines 9 to 15.
//
// Source: tests/YosysTestSuite/arch/ecp5/rom.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/case_stmt.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class Ecp5RomTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "rom.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(Ecp5RomTest, ReportsIllegalWireLhs) {
  // lines 9-15: ... : data = ...;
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
        << e.m_name << " at line " << e.m_line;
  }
}

TEST_F(Ecp5RomTest, Ports) {
  // line 4: module top(data, addr);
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
  ASSERT_EQ(module->getPorts()->size(), 2u);
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "port " << i;
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << expected[i].m_name;
  }
}

TEST_F(Ecp5RomTest, DataAndAddrAreNets) {
  // lines 5-6
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "data";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data", module->getVariables()), nullptr)
        << "data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 5u) << "addr";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr", module->getVariables()), nullptr)
        << "addr is a net, not a variable";
  }
}

TEST_F(Ecp5RomTest, CaseWithSevenItems) {
  // lines 8-16: six items and a default item.
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);
  ASSERT_EQ(module->getProcesses()->size(), 1u);
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr);
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 1u);
  ASSERT_EQ(block->getStmts()->at(0)->getAnyType(), hldb::AnyType::CaseStmt);
  const hldb::CaseStmt *const selection = static_cast<const hldb::CaseStmt *>(block->getStmts()->at(0));
  ASSERT_NE(selection->getCaseItems(), nullptr);
  EXPECT_EQ(selection->getCaseItems()->size(), 7u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
