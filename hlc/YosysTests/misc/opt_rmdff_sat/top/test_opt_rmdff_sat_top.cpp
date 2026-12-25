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

// Tests for tests/YosysTests/misc/opt_rmdff_sat
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a broadcast, a demultiplexer and a multiplexer connected by a top.
// Source under test: tests/YosysTests/misc/opt_rmdff_sat/top.v (84 lines),
// tests/YosysTests/misc/opt_rmdff_sat/bc.v (44 lines), tests/YosysTests/misc/opt_rmdff_sat/demux.v (57 lines),
// tests/YosysTests/misc/opt_rmdff_sat/mux.v (77 lines); the lines checked are quoted with each test.
// (The original flow runs Yosys on these four files and does not simulate them; they are compiled as they are
// read there.)
// Checked:
//   - 23.2.2.2, 6.7: the ports and nets of top
//   - 23.3.2.2: bc_din, demux and mux, their connections by name to nets and selects
//   - 23.10.2.2: the overrides SIZE = 2'd2 and WIDTH = 2'd3 of bc_din, bound to the parameters of bc
//   - 6.20.2: the parameters SIZE and WIDTH of bc
//   - 9.2.1, 10.3.2, 27.4: the initial procedure of bc, its continuous assignment, and the loop generate block
//     with three continuous assignments and an always procedure
//   - 23.2.2.2, 10.3.2, 9.4.2.2, 12.4, 12.5: the ports, continuous assignments and always @* bodies of demux and
//     mux

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_region.h>
#include <hldb/if_stmt.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsOptRmdffSatTopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "top.hlc"}); }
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
  // The text of a simple expression: a name, a constant, a bit- or part-select, or an operation on those
  // (binary operations in parentheses, the conditional operator as '(c ? a : b)').
  static std::string text(const hldb::Any *expr) {
    if (expr == nullptr) return "<null>";
    if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return std::string(ref->getName());
    if (const hldb::Constant *const constant = any_cast<hldb::Constant>(expr)) {
      return std::string(constant->getDecompile());
    }
    if (const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(expr)) {
      return text(select->getPrefix()) + "[" + text(select->getIndex()) + "]";
    }
    if (const hldb::PartSelect *const select = any_cast<hldb::PartSelect>(expr)) {
      if (select->getRange() == nullptr) return "?";
      return text(select->getPrefix()) + "[" + text(select->getRange()->getLeftExpr()) + ":" +
             text(select->getRange()->getRightExpr()) + "]";
    }
    const hldb::Operation *const operation = any_cast<hldb::Operation>(expr);
    if ((operation == nullptr) || (operation->getOperands() == nullptr)) return "?";
    std::vector<std::string> operands;
    for (const hldb::Any *const operand : *operation->getOperands()) operands.emplace_back(text(operand));
    const int32_t type = operation->getOpType();
    if ((type == vpiConditionOp) && (operands.size() == 3u)) {
      return "(" + operands[0] + " ? " + operands[1] + " : " + operands[2] + ")";
    }
    static const std::map<int32_t, std::string_view> symbols = {{vpiAddOp, "+"},
                                                                {vpiSubOp, "-"},
                                                                {vpiMultOp, "*"},
                                                                {vpiBitOrOp, "|"},
                                                                {vpiBitAndOp, "&"},
                                                                {vpiLogAndOp, "&&"},
                                                                {vpiLogOrOp, "||"},
                                                                {vpiNotOp, "!"},
                                                                {vpiUnaryAndOp, "&"},
                                                                {vpiBitNegOp, "~"},
                                                                {vpiEqOp, "=="},
                                                                {vpiLShiftOp, "<<"},
                                                                {vpiLtOp, "<"},
                                                                {vpiGtOp, ">"},
                                                                {vpiPosedgeOp, "posedge "},
                                                                {vpiNegedgeOp, "negedge "}};
    const std::map<int32_t, std::string_view>::const_iterator symbol = symbols.find(type);
    if (symbol == symbols.end()) return "?";
    if (operands.size() == 1u) return std::string(symbol->second) + operands[0];
    if (operands.size() == 2u) return "(" + operands[0] + " " + std::string(symbol->second) + " " + operands[1] + ")";
    return "?";
  }
};

// 23.2.2.2: top.v lines 1-12, 'module top( input clk, input rst, output wire din_ready, ...,
// output wire [2:0] dout_data );'
TEST_F(YosysTestsOptRmdffSatTopTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},      {"rst", vpiInput},        {"din_ready", vpiOutput},  {"din_valid", vpiInput},
      {"din_data", vpiInput}, {"dout_ready", vpiInput}, {"dout_valid", vpiOutput}, {"dout_data", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 8u) << "23.2.2: 8 ports";
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 2-24, the ports and the wires dout1_* .. din_bc_data
TEST_F(YosysTestsOptRmdffSatTopTest, TopNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rst is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "6.5: rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din_ready' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: din_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din_ready", module->getVariables()), nullptr)
        << "6.5: din_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: din_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din_valid", module->getVariables()), nullptr)
        << "6.5: din_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din_data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 3u) << "6.9.1: din_data is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din_data", module->getVariables()), nullptr)
        << "6.5: din_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout_ready' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout_ready", module->getVariables()), nullptr)
        << "6.5: dout_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout_valid", module->getVariables()), nullptr)
        << "6.5: dout_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout_data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 3u) << "6.9.1: dout_data is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout_data", module->getVariables()), nullptr)
        << "6.5: dout_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout1_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout1_ready' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout1_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout1_ready", module->getVariables()), nullptr)
        << "6.5: dout1_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout1_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout1_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout1_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout1_valid", module->getVariables()), nullptr)
        << "6.5: dout1_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout1_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout1_data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout1_data is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout1_data", module->getVariables()), nullptr)
        << "6.5: dout1_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout2_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout2_ready' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout2_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout2_ready", module->getVariables()), nullptr)
        << "6.5: dout2_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout2_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout2_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: dout2_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout2_valid", module->getVariables()), nullptr)
        << "6.5: dout2_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("dout2_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'dout2_data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: dout2_data is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("dout2_data", module->getVariables()), nullptr)
        << "6.5: dout2_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din_bc_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din_bc_ready' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: din_bc_ready is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din_bc_ready", module->getVariables()), nullptr)
        << "6.5: din_bc_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din_bc_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din_bc_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: din_bc_valid is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din_bc_valid", module->getVariables()), nullptr)
        << "6.5: din_bc_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din_bc_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din_bc_data' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: din_bc_data is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din_bc_data", module->getVariables()), nullptr)
        << "6.5: din_bc_data is a net, not a variable";
  }
}

// 23.3.2.2: top.v lines 26-41, 'bc #( .SIZE(2'd2), .WIDTH(2'd3) ) bc_din ( .clk(clk), .rst(rst),
// .din_valid(din_valid), .din_ready(din_ready), .din_data(din_data), .dout_valid(din_bc_valid),
// .dout_ready(din_bc_ready), .dout_data(din_bc_data) );'
TEST_F(YosysTestsOptRmdffSatTopTest, TopBc) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("bc_din", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'bc_din' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'bc_din' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("bc")) << "23.3.2: bc_din is an instance of bc";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module bc is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: bc_din has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 8u) << "23.3.2.2: 8 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .clk connects the net clk";
  }
  {
    // .rst(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .rst is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .rst connects the net rst";
  }
  {
    // .din_valid(din_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "din_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din_valid connects the net din_valid";
  }
  {
    // .din_ready(din_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "din_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din_ready connects the net din_ready";
  }
  {
    // .din_data(din_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "din_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din_data connects the net din_data";
  }
  {
    // .dout_valid(din_bc_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout_valid connects the net din_bc_valid";
  }
  {
    // .dout_ready(din_bc_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout_ready connects the net din_bc_ready";
  }
  {
    // .dout_data(din_bc_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout_data connects the net din_bc_data";
  }
}

// 23.10.2.2: top.v lines 26-29, 'bc #( .SIZE(2'd2), .WIDTH(2'd3) )' -- the parameter overrides by name are on
// the type of the instance
TEST_F(YosysTestsOptRmdffSatTopTest, TopBcOverrides) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("bc_din", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'bc_din' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of bc_din is not a module";
  ASSERT_NE(type->getParamAssigns(), nullptr) << "23.10.2.2: bc_din overrides no parameter";
  ASSERT_EQ(type->getParamAssigns()->size(), 2u) << "23.10.2.2: two overrides";
  const std::string_view names[] = {"SIZE", "WIDTH"};
  const std::string_view values[] = {"2'd2", "2'd3"};
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *type->getParamAssigns()) {
      const hldb::Parameter *const formal = hldb::getActual<hldb::Parameter>(assign->getLhs());
      if ((formal != nullptr) && (formal->getName() == names[i])) found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: no override is bound to the parameter " << names[i] << " of bc";
    const hldb::Constant *const value = found->getRhs<hldb::Constant>();
    ASSERT_NE(value, nullptr) << "23.10.2.2: the value of " << names[i] << " is a constant";
    EXPECT_EQ(value->getDecompile(), values[i]) << "23.10.2.2: " << names[i] << " is overridden with " << values[i];
  }
}

// 23.3.2.2: top.v lines 44-59, 'demux demux ( .clk(clk), .rst(rst), .din_valid(din_bc_valid[0]),
// .din_ready(din_bc_ready[0]), .din_data(din_bc_data[2:0]), .dout0_valid(dout1_valid), ... );'
TEST_F(YosysTestsOptRmdffSatTopTest, TopDemux) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("demux", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'demux' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'demux' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("demux")) << "23.3.2: demux is an instance of demux";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module demux is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: demux has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 11u) << "23.3.2.2: 11 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .clk connects the net clk";
  }
  {
    // .rst(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .rst is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .rst connects the net rst";
  }
  {
    // .din_valid(din_bc_valid[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "din_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din_valid is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .din_valid connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected)
        << "11.5.1: the bit-select selects din_bc_valid";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of din_bc_valid[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: din_bc_valid[0]";
  }
  {
    // .din_ready(din_bc_ready[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "din_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din_ready is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .din_ready connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected)
        << "11.5.1: the bit-select selects din_bc_ready";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of din_bc_ready[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: din_bc_ready[0]";
  }
  {
    // .din_data(din_bc_data[2:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "din_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din_data is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .din_data connects a part-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected)
        << "11.5.1: the part-select selects din_bc_data";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: din_bc_data[2:0] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of din_bc_data[2:0] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of din_bc_data[2:0] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("2")) << "11.5.1: din_bc_data[2:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "11.5.1: din_bc_data[2:0]";
  }
  {
    // .dout0_valid(dout1_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout0_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout0_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout0_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout1_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout1_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout0_valid connects the net dout1_valid";
  }
  {
    // .dout0_ready(dout1_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout0_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout0_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout0_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout1_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout1_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout0_ready connects the net dout1_ready";
  }
  {
    // .dout0_data(dout1_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout0_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout0_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout0_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout1_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout1_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout0_data connects the net dout1_data";
  }
  {
    // .dout1_valid(dout2_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout1_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout1_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout1_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout2_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout2_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout1_valid connects the net dout2_valid";
  }
  {
    // .dout1_ready(dout2_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout1_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout1_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout1_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout2_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout2_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout1_ready connects the net dout2_ready";
  }
  {
    // .dout1_data(dout2_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout1_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout1_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout1_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout2_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout2_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout1_data connects the net dout2_data";
  }
}

// 23.3.2.2: top.v lines 61-80, 'mux mux ( .clk(clk), .rst(rst), .ctrl_valid(din_bc_valid[1]),
// .ctrl_ready(din_bc_ready[1]), .ctrl_data(din_bc_data[2]), .din0_valid(dout1_valid), ... );'
TEST_F(YosysTestsOptRmdffSatTopTest, TopMux) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("mux", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'mux' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'mux' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("mux")) << "23.3.2: mux is an instance of mux";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module mux is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: mux has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 14u) << "23.3.2.2: 14 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .clk connects the net clk";
  }
  {
    // .rst(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .rst is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .rst connects the net rst";
  }
  {
    // .ctrl_valid(din_bc_valid[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "ctrl_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .ctrl_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .ctrl_valid is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .ctrl_valid connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected)
        << "11.5.1: the bit-select selects din_bc_valid";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of din_bc_valid[1] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("1")) << "11.5.1: din_bc_valid[1]";
  }
  {
    // .ctrl_ready(din_bc_ready[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "ctrl_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .ctrl_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .ctrl_ready is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .ctrl_ready connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected)
        << "11.5.1: the bit-select selects din_bc_ready";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of din_bc_ready[1] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("1")) << "11.5.1: din_bc_ready[1]";
  }
  {
    // .ctrl_data(din_bc_data[2])
    const hldb::NamedArgument *const argument = getArgument(instance, "ctrl_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .ctrl_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .ctrl_data is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .ctrl_data connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("din_bc_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'din_bc_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected)
        << "11.5.1: the bit-select selects din_bc_data";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of din_bc_data[2] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("2")) << "11.5.1: din_bc_data[2]";
  }
  {
    // .din0_valid(dout1_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "din0_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din0_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din0_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout1_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout1_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din0_valid connects the net dout1_valid";
  }
  {
    // .din0_ready(dout1_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "din0_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din0_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din0_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout1_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout1_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din0_ready connects the net dout1_ready";
  }
  {
    // .din0_data(dout1_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "din0_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din0_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din0_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout1_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout1_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din0_data connects the net dout1_data";
  }
  {
    // .din1_valid(dout2_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "din1_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din1_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din1_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout2_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout2_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din1_valid connects the net dout2_valid";
  }
  {
    // .din1_ready(dout2_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "din1_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din1_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din1_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout2_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout2_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din1_ready connects the net dout2_ready";
  }
  {
    // .din1_data(dout2_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "din1_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .din1_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .din1_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout2_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout2_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .din1_data connects the net dout2_data";
  }
  {
    // .dout_valid(dout_valid)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout_valid");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout_valid is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout_valid is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout_valid", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout_valid' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout_valid connects the net dout_valid";
  }
  {
    // .dout_ready(dout_ready)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout_ready");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout_ready is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout_ready is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout_ready", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout_ready' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout_ready connects the net dout_ready";
  }
  {
    // .dout_data(dout_data)
    const hldb::NamedArgument *const argument = getArgument(instance, "dout_data");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .dout_data is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .dout_data is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("dout_data", module->getNets());
    ASSERT_NE(expected, nullptr) << "'dout_data' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .dout_data connects the net dout_data";
  }
}

// 6.20.2: bc.v lines 2-5, 'module bc #( parameter SIZE=2, parameter WIDTH=16 )'
TEST_F(YosysTestsOptRmdffSatTopTest, BcParameters) {
  const hldb::Module *const module = getModule("bc");
  ASSERT_NE(module, nullptr) << "module 'bc' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"SIZE", "2"},
      {"WIDTH", "16"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 9.2.1, 10.4.1: bc.v lines 23-25, 'initial begin ready_reg = 0; end'
TEST_F(YosysTestsOptRmdffSatTopTest, BcInitial) {
  const hldb::Module *const module = getModule("bc");
  ASSERT_NE(module, nullptr) << "23.2: module 'bc' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.1: bc has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.1: bc itself has one procedure (the always is generated)";
  const hldb::Process *const process = module->getProcesses()->at(0);
  EXPECT_EQ(process->getAnyType(), hldb::AnyType::Initial) << "9.2.1: the procedure is an initial procedure";
  const hldb::Begin *const block = process->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the procedure is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds one assignment";
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(0));
  ASSERT_NE(assignment, nullptr) << "10.4.1: the statement is an assignment";
  EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: '=' is a blocking assignment";
  EXPECT_EQ(text(assignment->getLhs()) + " = " + text(assignment->getRhs()), std::string_view("ready_reg = 0"))
      << "10.4.1: 'ready_reg = 0'";
}

// 10.3.2, 11.4.9: bc.v line 42, 'assign din_ready = &ready_all;'
TEST_F(YosysTestsOptRmdffSatTopTest, BcContinuousAssignment) {
  const hldb::Module *const module = getModule("bc");
  ASSERT_NE(module, nullptr) << "23.2: module 'bc' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: bc has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "din_ready = &ready_all",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of bc, each 'target = value'";
}

// 27.4, 10.3.2: bc.v lines 27-41, 'generate for (i = 0; i < SIZE; i=i+1) begin assign
// ready_all[i] = dout_ready[i] | ready_reg[i]; assign dout_valid[i] = din_valid & !ready_reg[i];
// assign dout_data[(i+1)*WIDTH-1:i*WIDTH] = din_data; always @(posedge clk) ... end endgenerate'
TEST_F(YosysTestsOptRmdffSatTopTest, BcGenerateLoop) {
  const hldb::Module *const module = getModule("bc");
  ASSERT_NE(module, nullptr) << "23.2: module 'bc' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: bc has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: bc has one generate region";
  const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(module->getGenStmts()->at(0));
  ASSERT_NE(region, nullptr) << "27.3: 'generate ... endgenerate' is a generate region";
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  ASSERT_EQ(region->getStmts()->size(), 1u) << "27.3: the region holds one loop generate construct";
  const hldb::GenFor *const loop = any_cast<hldb::GenFor>(region->getStmts()->at(0));
  ASSERT_NE(loop, nullptr) << "27.4: 'for (i = 0; i < SIZE; i=i+1)' is a loop generate construct";
  EXPECT_EQ(text(loop->getCondition()), std::string_view("(i < SIZE)")) << "27.4: the loop condition";
  const hldb::GenBlock *const body = loop->getStmt<hldb::GenBlock>();
  ASSERT_NE(body, nullptr) << "27.4: the body of the loop is a generate block";
  ASSERT_NE(body->getProcesses(), nullptr) << "27.4: the generate block has no procedure";
  EXPECT_EQ(body->getProcesses()->size(), 1u) << "27.4: the generate block holds one always procedure";
  ASSERT_NE(body->getContAssigns(), nullptr) << "10.3.2: the loop generate block of bc has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *body->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "dout_data[(((i + 1) * WIDTH) - 1):(i * WIDTH)] = din_data",
      "dout_valid[i] = (din_valid & !ready_reg[i])",
      "ready_all[i] = (dout_ready[i] | ready_reg[i])",
  };
  EXPECT_EQ(found, expected)
      << "10.3.2: the continuous assignments of the loop generate block of bc, each 'target = value'";
}

// 23.2.2.2: demux.v lines 2-16, 'module demux ( input clk, input rst, output reg din_ready, ...,
// output wire [1:0] dout1_data );'
TEST_F(YosysTestsOptRmdffSatTopTest, DemuxPorts) {
  const hldb::Module *const module = getModule("demux");
  ASSERT_NE(module, nullptr) << "module 'demux' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},         {"rst", vpiInput},          {"din_ready", vpiOutput},   {"din_valid", vpiInput},
      {"din_data", vpiInput},    {"dout0_ready", vpiInput},  {"dout0_valid", vpiOutput}, {"dout0_data", vpiOutput},
      {"dout1_ready", vpiInput}, {"dout1_valid", vpiOutput}, {"dout1_data", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 11u) << "23.2.2: 11 ports";
  for (size_t i = 0; i < 11u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 10.3.2: demux.v lines 19, 21, 24, 27 and 28
TEST_F(YosysTestsOptRmdffSatTopTest, DemuxContinuousAssignments) {
  const hldb::Module *const module = getModule("demux");
  ASSERT_NE(module, nullptr) << "23.2: module 'demux' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: demux has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "din_s = din_data",      "din_s_ctrl = din_s[2:2]", "din_s_data = din_s[1:0]",
      "dout0_data = din_data", "dout1_data = din_data",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of demux, each 'target = value'";
}

// 9.4.2.2, 12.4, 12.5: demux.v lines 30-53, 'always @* begin din_ready = 1'bx; dout0_valid = 0; dout1_valid = 0;
// if (din_valid) begin case(din_s_ctrl) 0 : begin ... end 1 : begin ... end default: begin ... end endcase end end'
TEST_F(YosysTestsOptRmdffSatTopTest, DemuxBody) {
  const hldb::Module *const module = getModule("demux");
  ASSERT_NE(module, nullptr) << "23.2: module 'demux' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: demux has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: demux has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  EXPECT_TRUE(control->getIsImplicitControl()) << "9.4.2.2: '@*' is an implicit event expression";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 4u) << "9.3.1: three assignments and an if statement";
  const std::string_view defaults[] = {"din_ready = 1'bx", "dout0_valid = 0", "dout1_valid = 0"};
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(i));
    ASSERT_NE(assignment, nullptr) << "10.4.1: statement " << i << " is an assignment";
    EXPECT_EQ(text(assignment->getLhs()) + " = " + text(assignment->getRhs()), defaults[i])
        << "10.4.1: statement " << i;
  }
  const hldb::IfStmt *const test = any_cast<hldb::IfStmt>(block->getStmts()->at(3));
  ASSERT_NE(test, nullptr) << "12.4: 'if (din_valid) ...' without else is an if statement";
  EXPECT_EQ(text(test->getCondition()), std::string_view("din_valid")) << "12.4: the condition is din_valid";
  const hldb::Begin *const inner = test->getStmt<hldb::Begin>();
  ASSERT_NE(inner, nullptr) << "12.4: the if branch is a begin-end block";
  ASSERT_NE(inner->getStmts(), nullptr) << "9.3.1: the if branch is empty";
  ASSERT_EQ(inner->getStmts()->size(), 1u) << "9.3.1: the if branch holds one case statement";
  const hldb::CaseStmt *const choice = any_cast<hldb::CaseStmt>(inner->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "12.5: 'case(din_s_ctrl)' is a case statement";
  EXPECT_EQ(text(choice->getCondition()), std::string_view("din_s_ctrl")) << "12.5: the case expression";
  ASSERT_NE(choice->getCaseItems(), nullptr) << "12.5: the case statement has no item";
  ASSERT_EQ(choice->getCaseItems()->size(), 3u) << "12.5: items 0 and 1 and a default";
  EXPECT_EQ(choice->getCaseItems()->at(2)->getExprs(), nullptr) << "12.5: the last item is the default";
}

// 23.2.2.2: mux.v lines 2-19, 'module mux ( input clk, input rst, output reg ctrl_ready, ...,
// output wire [2:0] dout_data );'
TEST_F(YosysTestsOptRmdffSatTopTest, MuxPorts) {
  const hldb::Module *const module = getModule("mux");
  ASSERT_NE(module, nullptr) << "module 'mux' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},         {"rst", vpiInput},         {"ctrl_ready", vpiOutput}, {"ctrl_valid", vpiInput},
      {"ctrl_data", vpiInput},   {"din0_ready", vpiOutput}, {"din0_valid", vpiInput},  {"din0_data", vpiInput},
      {"din1_ready", vpiOutput}, {"din1_valid", vpiInput},  {"din1_data", vpiInput},   {"dout_ready", vpiInput},
      {"dout_valid", vpiOutput}, {"dout_data", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 14u) << "23.2.2: 14 ports";
  for (size_t i = 0; i < 14u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 10.3.2, 6.5: mux.v lines 28-73 -- ten continuous assignments, some of them to variables
// (dout_s, dout_s_ctrl, ctrl_ready, dout_valid), each written by one continuous assignment only.
TEST_F(YosysTestsOptRmdffSatTopTest, MuxContinuousAssignments) {
  const hldb::Module *const module = getModule("mux");
  ASSERT_NE(module, nullptr) << "23.2: module 'mux' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: mux has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "ctrl_ready = (ctrl_valid ? handshake : dout_ready)",
      "ctrl_s = ctrl_data",
      "din0_s = din0_data",
      "din1_s = din1_data",
      "dout_data = dout_s",
      "dout_s[1:0] = dout_s_data",
      "dout_s[2:2] = dout_s_ctrl",
      "dout_s_ctrl = ctrl_s",
      "dout_valid = (ctrl_valid && din_valid_sel)",
      "handshake = (dout_valid && dout_ready)",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of mux, each 'target = value'";
}

// 9.4.2.2, 12.4, 12.5: mux.v lines 44-69, 'always @* begin din0_ready = ...; din1_ready = ...;
// dout_s_data = { 2 {1'bx}}; din_valid_sel = 0; if (ctrl_valid) begin case( ctrl_data ) 0 : ... 1 : ...
// default: ... endcase end end'
TEST_F(YosysTestsOptRmdffSatTopTest, MuxBody) {
  const hldb::Module *const module = getModule("mux");
  ASSERT_NE(module, nullptr) << "23.2: module 'mux' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: mux has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: mux has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  EXPECT_TRUE(control->getIsImplicitControl()) << "9.4.2.2: '@*' is an implicit event expression";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 5u) << "9.3.1: four assignments and an if statement";
  const std::string_view targets[] = {"din0_ready", "din1_ready", "dout_s_data", "din_valid_sel"};
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(i));
    ASSERT_NE(assignment, nullptr) << "10.4.1: statement " << i << " is an assignment";
    EXPECT_EQ(text(assignment->getLhs()), targets[i]) << "10.4.1: statement " << i << " writes " << targets[i];
  }
  const hldb::IfStmt *const test = any_cast<hldb::IfStmt>(block->getStmts()->at(4));
  ASSERT_NE(test, nullptr) << "12.4: 'if (ctrl_valid) ...' without else is an if statement";
  EXPECT_EQ(text(test->getCondition()), std::string_view("ctrl_valid")) << "12.4: the condition is ctrl_valid";
  const hldb::Begin *const inner = test->getStmt<hldb::Begin>();
  ASSERT_NE(inner, nullptr) << "12.4: the if branch is a begin-end block";
  ASSERT_NE(inner->getStmts(), nullptr) << "9.3.1: the if branch is empty";
  ASSERT_EQ(inner->getStmts()->size(), 1u) << "9.3.1: the if branch holds one case statement";
  const hldb::CaseStmt *const choice = any_cast<hldb::CaseStmt>(inner->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "12.5: 'case( ctrl_data )' is a case statement";
  EXPECT_EQ(text(choice->getCondition()), std::string_view("ctrl_data")) << "12.5: the case expression";
  ASSERT_NE(choice->getCaseItems(), nullptr) << "12.5: the case statement has no item";
  ASSERT_EQ(choice->getCaseItems()->size(), 3u) << "12.5: items 0 and 1 and a default";
  EXPECT_EQ(choice->getCaseItems()->at(2)->getExprs(), nullptr) << "12.5: the last item is the default";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
