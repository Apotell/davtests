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

// Tests for tests/YosysTests/backends/write_xaiger_mem
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a dual-port RAM top, and a testbench.
// Source under test: tests/YosysTests/backends/common.v (58 lines),
// tests/YosysTests/backends/write_xaiger_mem/top_clean.v (52 lines),
// tests/YosysTests/backends/write_xaiger_mem/testbench.v (80 lines); the lines checked are quoted with each
// test.
// Checked:
//   - 23.2.2.2, 23.2.2.3: the ports of top in list order: data_a, data_b, addr_a, addr_b, we_a, we_b, re_a, re_b,
//     clka, clkb inputs (nets), q_a, q_b outputs ('output reg': variables)
//   - 7.4.2: ram is a fixed-size unpacked array [63:0] of 8-bit elements
//   - 9.2.1, 9.2.2, 9.4.2: top has one initial procedure and two always procedures on posedge clka and posedge
//     clkb
//   - 23.3.2.2: testbench.v, uut connects top by name to the variables of testbench and the nets q_a and q_b
//   - 6.8: the initializers of the variables of testbench
//   - 23.3.2.2, 11.4.7: port_a_test and port_b_test are instances of uut_mem_checker; .en(!we_a) is a logical
//     negation
//   - 23.2.2, 9.2.2: uut_mem_checker takes four inputs and holds one always procedure
//   - common.v: the checker modules assert_equal, assert_dff, assert_tri, assert_Z, assert_comb take inputs and
//     hold one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsWriteXaigerMemTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_xaiger_mem.hlc"}); }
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

// 23.2.2.2: top_clean.v lines 1-7, 'module top ( input [7:0] data_a, data_b, input [6:1] addr_a, addr_b,
// input we_a, we_b, re_a, re_b, clka, clkb, output reg [7:0] q_a, q_b );'
TEST_F(YosysTestsWriteXaigerMemTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"data_a", vpiInput}, {"data_b", vpiInput}, {"addr_a", vpiInput}, {"addr_b", vpiInput},
      {"we_a", vpiInput},   {"we_b", vpiInput},   {"re_a", vpiInput},   {"re_b", vpiInput},
      {"clka", vpiInput},   {"clkb", vpiInput},   {"q_a", vpiOutput},   {"q_b", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 12u) << "23.2.2: 12 ports";
  for (size_t i = 0; i < 12u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.5, 23.2.2.3: top_clean.v lines 3-6 -- inputs without a data type are nets, 'output reg' ports
// variables.
TEST_F(YosysTestsWriteXaigerMemTest, TopDeclarations) {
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_b", module->getVariables()), nullptr)
        << "6.5: data_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_a is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_a", module->getVariables()), nullptr)
        << "6.5: addr_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_b is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_b", module->getVariables()), nullptr)
        << "6.5: addr_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("we_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'we_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: we_a is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("we_a", module->getVariables()), nullptr)
        << "6.5: we_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clka", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clka' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clka is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clka", module->getVariables()), nullptr)
        << "6.5: clka is a net, not a variable";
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
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_b", module->getNets()), nullptr) << "6.5: q_b is a variable, not a net";
  }
}

// 7.4.2, 6.8: top_clean.v line 9, 'reg [7:0] ram[63:0];' -- a fixed-size unpacked array of 64 elements of 8 bits
TEST_F(YosysTestsWriteXaigerMemTest, TopRam) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Variable *const ram = hldb::findByName<hldb::Variable>("ram", module->getVariables());
  ASSERT_NE(ram, nullptr) << "6.8: the variable ram is not declared";
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(ram);
  ASSERT_NE(array, nullptr) << "7.4.2: ram is an unpacked array";
  EXPECT_FALSE(array->getPacked()) << "7.4.2: the dimension [63:0] follows the name, so it is unpacked";
  EXPECT_EQ(array->getArrayType(), vpiStaticArray) << "7.4.2: a fixed-size array";
  ASSERT_NE(array->getRange(), nullptr) << "7.4.2: ram has the range [63:0]";
  const hldb::Constant *const left = array->getRange()->getLeftExpr<hldb::Constant>();
  const hldb::Constant *const right = array->getRange()->getRightExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr) << "7.4.2: the left bound of [63:0] is a constant";
  ASSERT_NE(right, nullptr) << "7.4.2: the right bound of [63:0] is a constant";
  EXPECT_EQ(left->getDecompile(), std::string_view("63")) << "7.4.2: ram[63:0]";
  EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "7.4.2: ram[63:0]";
  EXPECT_EQ(hldb::getBitWidth(ram).value_or(0), 8u) << "7.4.1: each element of ram is 8 bits wide";
}

// 9.2.1, 9.2.2: top_clean.v lines 11-50, 'initial begin ... end' and two 'always @ (posedge ...)'.
TEST_F(YosysTestsWriteXaigerMemTest, TopProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"top", 1, 2},
  };
  for (const Expected &e : expected) {
    const hldb::Module *const module = getModule(e.m_module);
    ASSERT_NE(module, nullptr) << "23.2: module '" << e.m_module << "' not found";
    size_t initials = 0;
    size_t always = 0;
    if (module->getProcesses() != nullptr) {
      for (const hldb::Process *const process : *module->getProcesses()) {
        if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
        if (process->getAnyType() == hldb::AnyType::Always) ++always;
      }
    }
    EXPECT_EQ(initials, e.m_initials) << "9.2.1: the initial procedures of " << e.m_module;
    EXPECT_EQ(always, e.m_always) << "9.2.2: the always procedures of " << e.m_module;
  }
}

// 9.4.2: top_clean.v lines 17 and 35, 'always @ (posedge clka)', 'always @ (posedge clkb)'
TEST_F(YosysTestsWriteXaigerMemTest, TopEventControls) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: each always procedure of top starts with an event control";
    std::vector<const hldb::Any *> events;
    const hldb::Operation *const either = control->getCondition<hldb::Operation>();
    if ((either != nullptr) && (either->getOpType() == vpiEventOrOp) && (either->getOperands() != nullptr)) {
      for (const hldb::Any *const operand : *either->getOperands()) events.emplace_back(operand);
    } else {
      events.emplace_back(control->getCondition());
    }
    std::string text;
    for (const hldb::Any *const event : events) {
      if (!text.empty()) text += " or ";
      const hldb::Operation *const edge = any_cast<hldb::Operation>(event);
      if ((edge == nullptr) || (edge->getOperands() == nullptr) || (edge->getOperands()->size() != 1u)) {
        text += "?";
        continue;
      }
      if (edge->getOpType() == vpiPosedgeOp) {
        text += "posedge ";
      } else if (edge->getOpType() == vpiNegedgeOp) {
        text += "negedge ";
      } else {
        text += "? ";
      }
      const hldb::RefObj *const signal = any_cast<hldb::RefObj>(edge->getOperands()->at(0));
      text += (signal != nullptr) ? std::string(signal->getName()) : std::string("?");
    }
    found.emplace_back(text);
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {"posedge clka", "posedge clkb"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of top";
}

// 23.3.2.2: testbench.v lines 29-42, 'top uut ( .data_a(data_a), ..., .re_b(re_b), .clka(clk),
// .clkb(clk), .q_a(q_a), .q_b(q_b) );'
TEST_F(YosysTestsWriteXaigerMemTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 12u) << "23.3.2.2: 12 connections by name";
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
    // .data_b(data_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "data_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .data_b is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .data_b is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("data_b", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'data_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .data_b connects the variable data_b";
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
    // .addr_b(addr_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "addr_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .addr_b is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .addr_b is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("addr_b", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'addr_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .addr_b connects the variable addr_b";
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
    // .we_b(we_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "we_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .we_b is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .we_b is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("we_b", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'we_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .we_b connects the variable we_b";
  }
  {
    // .re_a(re_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "re_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .re_a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .re_a is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("re_a", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'re_a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .re_a connects the variable re_a";
  }
  {
    // .re_b(re_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "re_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .re_b is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .re_b is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("re_b", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'re_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .re_b connects the variable re_b";
  }
  {
    // .clka(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clka");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clka is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clka is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clka connects the variable clk";
  }
  {
    // .clkb(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clkb");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clkb is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clkb is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clkb connects the variable clk";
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
  {
    // .q_b(q_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "q_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .q_b is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q_b is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("q_b", module->getNets());
    ASSERT_NE(expected, nullptr) << "'q_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .q_b connects the net q_b";
  }
}

// 6.8: testbench.v lines 2 and 18-27, 'reg clk;', 'reg [7:0] data_a = 0;', ...,
// 'reg mem_init = 0;'
TEST_F(YosysTestsWriteXaigerMemTest, TestbenchInitializers) {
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
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("data_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'data_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: data_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: data_b is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'addr_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: addr_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: addr_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'addr_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: addr_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: addr_b is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'we_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: we_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: we_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'we_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: we_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: we_b is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("re_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 're_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: re_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: re_a is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("re_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 're_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: re_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: re_b is initialized to 1";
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

// 23.3.2.2: testbench.v line 65, 'uut_mem_checker port_a_test(.clk(clk), .init(mem_init),
// .en(!we_a), .A(q_a));'
TEST_F(YosysTestsWriteXaigerMemTest, TestbenchPortAChecker) {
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
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4.7: !we_a is a logical negation";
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

// 23.3.2.2: testbench.v line 66, 'uut_mem_checker port_b_test(.clk(clk), .init(mem_init),
// .en(!we_b), .A(q_b));'
TEST_F(YosysTestsWriteXaigerMemTest, TestbenchPortBChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("port_b_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'port_b_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'port_b_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("uut_mem_checker"))
      << "23.3.2: port_b_test is an instance of uut_mem_checker";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module uut_mem_checker is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: port_b_test has no connection";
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
    // .en(!we_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Operation *const operation = argument->getHighConn<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "23.3.2.2: .en connects an expression";
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4.7: !we_b is a logical negation";
  }
  {
    // .A(q_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("q_b", module->getNets());
    ASSERT_NE(expected, nullptr) << "'q_b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net q_b";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always procedure.
TEST_F(YosysTestsWriteXaigerMemTest, CheckerModules) {
  {
    // module assert_equal(input clk, input test, input pat);
    const hldb::Module *const module = getModule("assert_equal");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_equal' not found";
    const std::string_view names[] = {"clk", "test", "pat"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_equal has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_equal has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_equal";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_equal is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_equal has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_equal has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_equal is an always procedure";
  }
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
