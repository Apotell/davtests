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

// Tests for tests/YosysTests/architecture/synth_ice40_mem
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a RAM written in a procedure, two instances of a vendor RAM cell that is not part of the compilation,
// and a testbench. Source under test: tests/YosysTests/architecture/common.v (47 lines),
// tests/YosysTests/architecture/synth_ice40_mem/top.v (60 lines),
// tests/YosysTests/architecture/synth_ice40_mem/testbench.v (64 lines); the lines checked are quoted with each
// test.
// Checked:
//   - 23.3.2: top.v lines 24 and 42, SB_RAM40_4K is defined nowhere: UnsupportedTypespec, at SB_RAM40_4K
//   - 23.2.2: the ports of top in list order; q_a, q_b, q_c are variables (output reg), data_a and addr_a nets
//   - 5.6.1, 23.3.2.2: the escaped instance names \ram.0.0.0 and \ram.0.0.1 name the instances ram.0.0.0 and
//     ram.0.0.1; ram.0.0.0 connects its eleven ports by name, ram.0.0.1 its RDATA to q_c
//   - 23.10.2.2: ram.0.0.0 overrides READ_MODE, WRITE_MODE and INIT_FILE by name
//   - 23.3.2.2: testbench.v line 24, uut connects five ports of top by name and leaves q_b and q_c unconnected
//   - 6.8: the initializers of the testbench variables
//   - 23.3.2.2: port_a_test connects uut_mem_checker by name, .en to the expression !we_a
//   - common.v and testbench.v: the checker modules

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsSynthIce40MemTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "synth_ice40_mem.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

// 23.3.2: top.v lines 24 and 42, 'SB_RAM40_4K #(...) \ram.0.0.0 (...);' -- the vendor RAM cell is not
// part of the compilation.
TEST_F(YosysTestsSynthIce40MemTest, ReportsUnsupportedTypespec) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"SB_RAM40_4K", 24, 2},
      {"SB_RAM40_4K", 42, 4},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, e.m_name, e.m_line, e.m_column), nullptr)
        << "23.3.2: the module " << e.m_name << " instantiated at line " << e.m_line << " is not defined";
  }
}

// 23.2.2: top.v lines 1-9, 'module top (input [7:0] data_a, input [6:1] addr_a, input we_a, clk,
// output reg [7:0] q_a, output reg [15:0] q_b, output reg [15:0] q_c);'
TEST_F(YosysTestsSynthIce40MemTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"data_a", vpiInput}, {"addr_a", vpiInput}, {"we_a", vpiInput}, {"clk", vpiInput},
      {"q_a", vpiOutput},   {"q_b", vpiOutput},   {"q_c", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 7u) << "23.2.2: 7 ports";
  for (size_t i = 0; i < 7u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.5, 23.2.2.3: top.v lines 3-8 -- inputs without a data type are nets, 'output reg' ports variables.
TEST_F(YosysTestsSynthIce40MemTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_a", module->getVariables()), nullptr)
        << "6.5: data_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_a is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_a", module->getVariables()), nullptr)
        << "6.5: addr_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("we_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'we_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: we_a is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("we_a", module->getVariables()), nullptr)
        << "6.5: we_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_a", module->getNets()), nullptr) << "6.5: q_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: q_b is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_b", module->getNets()), nullptr) << "6.5: q_b is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_c", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_c' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: q_c is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_c", module->getNets()), nullptr) << "6.5: q_c is a variable, not a net";
  }
}

// 5.6.1, 23.3.2.2: top.v lines 24-40, 'SB_RAM40_4K #(...) \ram.0.0.0  ( .MASK(16'hxxxx), ... );' --
// the backslash and the white space that ends an escaped identifier are not part of it.
TEST_F(YosysTestsSynthIce40MemTest, Ram000Connections) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("ram.0.0.0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'ram.0.0.0' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'ram.0.0.0' names no definition";
  EXPECT_EQ(type->getName(), std::string_view("SB_RAM40_4K")) << "23.3.2: ram.0.0.0 is an instance of SB_RAM40_4K";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: ram.0.0.0 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 11u) << "23.3.2.2: 11 connections by name";
  {
    // .MASK(16'hxxxx)
    const hldb::NamedArgument *const argument = getArgument(instance, "MASK");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .MASK is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .MASK is a connection by name";
    const hldb::Constant *const constant = argument->getHighConn<hldb::Constant>();
    ASSERT_NE(constant, nullptr) << "23.3.2.2: .MASK connects a constant";
    EXPECT_EQ(constant->getDecompile(), std::string_view("16'hxxxx")) << "23.3.2.2: .MASK connects 16'hxxxx";
  }
  {
    // .RADDR({ 5'h00, addr_a })
    const hldb::NamedArgument *const argument = getArgument(instance, "RADDR");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .RADDR is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RADDR is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .RADDR connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiConcatOp) << "11.4.12: .RADDR connects a concatenation";
  }
  {
    // .RCLK(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "RCLK");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .RCLK is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RCLK is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .RCLK connects the net clk";
  }
  {
    // .RCLKE(1'h1)
    const hldb::NamedArgument *const argument = getArgument(instance, "RCLKE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .RCLKE is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RCLKE is a connection by name";
    const hldb::Constant *const constant = argument->getHighConn<hldb::Constant>();
    ASSERT_NE(constant, nullptr) << "23.3.2.2: .RCLKE connects a constant";
    EXPECT_EQ(constant->getDecompile(), std::string_view("1'h1")) << "23.3.2.2: .RCLKE connects 1'h1";
  }
  {
    // .RDATA(q_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "RDATA");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .RDATA is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RDATA is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("q_b", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'q_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .RDATA connects the variable q_b";
  }
  {
    // .RE(1'h1)
    const hldb::NamedArgument *const argument = getArgument(instance, "RE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .RE is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RE is a connection by name";
    const hldb::Constant *const constant = argument->getHighConn<hldb::Constant>();
    ASSERT_NE(constant, nullptr) << "23.3.2.2: .RE connects a constant";
    EXPECT_EQ(constant->getDecompile(), std::string_view("1'h1")) << "23.3.2.2: .RE connects 1'h1";
  }
  {
    // .WADDR({ 5'h00, addr_a })
    const hldb::NamedArgument *const argument = getArgument(instance, "WADDR");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .WADDR is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .WADDR is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .WADDR connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiConcatOp) << "11.4.12: .WADDR connects a concatenation";
  }
  {
    // .WCLK(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "WCLK");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .WCLK is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .WCLK is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .WCLK connects the net clk";
  }
  {
    // .WCLKE(we_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "WCLKE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .WCLKE is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .WCLKE is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("we_a", module->getNets());
    ASSERT_NE(expected, nullptr) << "'we_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .WCLKE connects the net we_a";
  }
  {
    // .WDATA({ 1'hx, data_a[7], ... })
    const hldb::NamedArgument *const argument = getArgument(instance, "WDATA");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .WDATA is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .WDATA is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .WDATA connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiConcatOp) << "11.4.12: .WDATA connects a concatenation";
  }
  {
    // .WE(1'h1)
    const hldb::NamedArgument *const argument = getArgument(instance, "WE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .WE is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .WE is a connection by name";
    const hldb::Constant *const constant = argument->getHighConn<hldb::Constant>();
    ASSERT_NE(constant, nullptr) << "23.3.2.2: .WE connects a constant";
    EXPECT_EQ(constant->getDecompile(), std::string_view("1'h1")) << "23.3.2.2: .WE connects 1'h1";
  }
}

// 23.10.2.2: top.v lines 24-27, '#( .READ_MODE(2'h1), .WRITE_MODE(2'h1), .INIT_FILE("../init.txt") )'
TEST_F(YosysTestsSynthIce40MemTest, Ram000Overrides) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("ram.0.0.0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "5.6.1: instance 'ram.0.0.0' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'ram.0.0.0' names no definition";
  ASSERT_NE(type->getParamAssigns(), nullptr) << "23.10.2.2: ram.0.0.0 has no parameter override";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {{"READ_MODE", "2'h1"}, {"WRITE_MODE", "2'h1"}, {"INIT_FILE", "\"../init.txt\""}};
  ASSERT_EQ(type->getParamAssigns()->size(), 3u) << "23.10.2.2: three overrides by name";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::ParamAssign *const assign = type->getParamAssigns()->at(i);
    const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr) << "23.10.2.2: override " << i << " names a parameter";
    EXPECT_EQ(lhs->getName(), expected[i].m_name) << "23.10.2.2: override " << i;
    const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
    ASSERT_NE(rhs, nullptr) << "23.10.2.2: the value of " << expected[i].m_name << " is a constant";
    EXPECT_EQ(rhs->getDecompile(), expected[i].m_value) << "23.10.2.2: the value of " << expected[i].m_name;
  }
}

// 5.6.1, 23.3.2.2: top.v lines 42-58, '\ram.0.0.1  ( ..., .RDATA(q_c), ... );'
TEST_F(YosysTestsSynthIce40MemTest, Ram001ReadsIntoQc) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("ram.0.0.1", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "5.6.1: instance 'ram.0.0.1' not found";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: ram.0.0.1 has no connection";
  EXPECT_EQ(instance->getArguments()->size(), 11u) << "23.3.2.2: eleven connections by name";
  const hldb::NamedArgument *const argument = getArgument(instance, "RDATA");
  ASSERT_NE(argument, nullptr) << "23.3.2.2: .RDATA is not connected";
  const hldb::Variable *const qc = hldb::findByName<hldb::Variable>("q_c", module->getVariables());
  ASSERT_NE(qc, nullptr) << "23.2.2.3: q_c is a variable";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), qc) << "23.3.2.2: .RDATA connects q_c";
}

// 23.3.2.2: testbench.v lines 24-30, 'top uut (.data_a(data_a), .addr_a(addr_a), .we_a(we_a), .clk(clk),
// .q_a(q_a));' -- q_b and q_c are not listed, so they are left unconnected.
TEST_F(YosysTestsSynthIce40MemTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2.2: 5 connections by name";
  {
    // .data_a(data_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "data_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .data_a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .data_a is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("data_a", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'data_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .data_a connects the variable data_a";
  }
  {
    // .addr_a(addr_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "addr_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .addr_a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .addr_a is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("addr_a", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'addr_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .addr_a connects the variable addr_a";
  }
  {
    // .we_a(we_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "we_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .we_a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .we_a is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("we_a", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'we_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .we_a connects the variable we_a";
  }
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clk connects the variable clk";
  }
  {
    // .q_a(q_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "q_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .q_a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q_a is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("q_a", module->getNets());
    ASSERT_NE(expected, nullptr) << "'q_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .q_a connects the net q_a";
  }
}

// 6.8: testbench.v lines 2 and 18-22, 'reg clk;', 'reg [7:0] data_a = 0;', ... 'reg mem_init = 0;'
TEST_F(YosysTestsSynthIce40MemTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("data_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'data_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: data_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: data_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'addr_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: addr_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: addr_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'we_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: we_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: we_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mem_init", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'mem_init' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: mem_init has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: mem_init is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v line 50, 'uut_mem_checker port_a_test(.clk(clk), .init(mem_init), .en(!we_a),
// .A(q_a));'
TEST_F(YosysTestsSynthIce40MemTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("port_a_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'port_a_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'port_a_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("uut_mem_checker"))
      << "23.3.2: port_a_test is an instance of uut_mem_checker";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module uut_mem_checker is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: port_a_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.2: 4 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clk connects the variable clk";
  }
  {
    // .init(mem_init)
    const hldb::NamedArgument *const argument = getArgument(instance, "init");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .init is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .init is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("mem_init", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'mem_init' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .init connects the variable mem_init";
  }
  {
    // .en(!we_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .en connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4.7: .en connects the logical negation !we_a";
  }
  {
    // .A(q_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("q_a", module->getNets());
    ASSERT_NE(expected, nullptr) << "'q_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net q_a";
  }
}

// 23.2.2, 9.2.2: common.v and testbench.v lines 54-64 -- each checker module takes inputs and
// holds one always procedure.
TEST_F(YosysTestsSynthIce40MemTest, CheckerModules) {
  {
    // module assert_dff(input clk, input test, input pat);
    const hldb::Module *const module = getModule("assert_dff");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_dff' not found";
    const std::string_view names[] = {"clk", "test", "pat"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_dff has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_dff has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_dff";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_dff is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_dff has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_dff has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_dff is an always procedure";
  }
  {
    // module assert_tri(input en, input A, input B);
    const hldb::Module *const module = getModule("assert_tri");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_tri' not found";
    const std::string_view names[] = {"en", "A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_tri has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_tri has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_tri";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_tri is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_tri has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_tri has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_tri is an always procedure";
  }
  {
    // module assert_Z(input clk, input A);
    const hldb::Module *const module = getModule("assert_Z");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_Z' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_Z has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_Z has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_Z";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_Z is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_Z has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_Z has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_Z is an always procedure";
  }
  {
    // module assert_comb(input A, input B);
    const hldb::Module *const module = getModule("assert_comb");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_comb' not found";
    const std::string_view names[] = {"A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_comb has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_comb has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_comb";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_comb is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_comb has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_comb has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_comb is an always procedure";
  }
  {
    // module uut_mem_checker(input clk, input init, input en, input A);
    const hldb::Module *const module = getModule("uut_mem_checker");
    ASSERT_NE(module, nullptr) << "23.2: module 'uut_mem_checker' not found";
    const std::string_view names[] = {"clk", "init", "en", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: uut_mem_checker has no port";
    ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: uut_mem_checker has 4 ports";
    for (size_t i = 0; i < 4u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of uut_mem_checker";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of uut_mem_checker is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: uut_mem_checker has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: uut_mem_checker has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of uut_mem_checker is an always procedure";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
