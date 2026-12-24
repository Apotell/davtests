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

// Tests for tests/YosysTests/backends/write_smv_logic
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a logic module top with signed outputs, and a testbench.
// Source under test: tests/YosysTests/backends/common.v (58 lines),
// tests/YosysTests/backends/write_smv_logic/top.v (22 lines),
// tests/YosysTests/backends/write_smv_logic/testbench.v (38 lines); the lines checked are quoted with each
// test.
// Checked:
//   - 23.2.2.2: the ports x, y, z, clk, A (inputs) and B, C, D, E (outputs) of top, in list order; all 1-bit nets,
//     B to E signed
//   - 10.3.2: the three continuous assignments of top (lines 14-16; BUG is not defined)
//   - 23.3.2.2, 11.5.1: testbench.v lines 20-27, uut connects top by name: part-selects and bit-selects of in, and
//     the net B
//   - 6.7, 6.8: testbench declares the variable in [0:7] and the nets patt_B, B, x, y, z, A; five continuous
//     assignments (lines 29-33)
//   - 23.3.2.2: out_test is an instance of assert_comb connected to patt_B and B
//   - common.v: the checker modules assert_equal, assert_dff, assert_tri, assert_Z, assert_comb take inputs and
//     hold one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsWriteSmvLogicTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_smv_logic.hlc"}); }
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

// 23.2.2.2: top.v lines 1-11, 'module top ( input x, input y, input z, input clk, input A,
// output signed B, output signed C,D,E );'
TEST_F(YosysTestsWriteSmvLogicTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"x", vpiInput},  {"y", vpiInput},  {"z", vpiInput},  {"clk", vpiInput}, {"A", vpiInput},
      {"B", vpiOutput}, {"C", vpiOutput}, {"D", vpiOutput}, {"E", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 9u) << "23.2.2: 9 ports";
  for (size_t i = 0; i < 9u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.5, 23.2.2.3: top.v lines 3-10 -- ports declared without a data type are nets.
TEST_F(YosysTestsWriteSmvLogicTest, TopNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("x", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'x' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: x is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("x", module->getVariables()), nullptr)
        << "6.5: x is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("y", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'y' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: y is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("y", module->getVariables()), nullptr)
        << "6.5: y is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("z", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'z' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: z is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("z", module->getVariables()), nullptr)
        << "6.5: z is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: A is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'B' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: B is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("B", module->getVariables()), nullptr)
        << "6.5: B is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("C", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'C' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: C is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("C", module->getVariables()), nullptr)
        << "6.5: C is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("D", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'D' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: D is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("D", module->getVariables()), nullptr)
        << "6.5: D is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("E", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'E' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: E is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("E", module->getVariables()), nullptr)
        << "6.5: E is a net, not a variable";
  }
}

// 23.2.2.3: top.v lines 9-10, 'output signed B,', 'output signed C,D,E'
TEST_F(YosysTestsWriteSmvLogicTest, TopSignedOutputs) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  for (std::string_view name : {"B", "C", "D", "E"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets());
    ASSERT_NE(net, nullptr) << "23.2.2.3: net '" << name << "' not found";
    const hldb::Typespec *const typespec = hldb::getTypespec(net);
    ASSERT_NE(typespec, nullptr) << "23.2.2.3: " << name << " has no type";
    EXPECT_TRUE(hldb::getSigned(typespec)) << "23.2.2.3: " << name << " is declared signed";
  }
}

// 10.3.2, 22.6: top.v lines 13-17, '`ifndef BUG' -- 'assign B = (x || y || !z)? (A & z) : ~x;',
// 'assign {D,C} = {y,z} >>> 1;', 'assign E = {x,y,z} / 3;'
TEST_F(YosysTestsWriteSmvLogicTest, TopContinuousAssignments) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: top has no continuous assignment";
  EXPECT_EQ(module->getContAssigns()->size(), 3u) << "10.3.2: top has 3 continuous assignments";
}

// 23.3.2.2: testbench.v lines 20-27, 'top uut ( .x(in[1:2]), .y(in[3:4]), .z(in[5:6]), .clk(in[0]),
// .A(in[7]), .B(B) );'
TEST_F(YosysTestsWriteSmvLogicTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 6u) << "23.3.2.2: 6 connections by name";
  {
    // .x(in[1:2])
    const hldb::NamedArgument *const argument = getArgument(instance, "x");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .x is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .x is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .x connects a part-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the part-select selects in";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: in[1:2] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of in[1:2] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of in[1:2] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("1")) << "11.5.1: in[1:2]";
    EXPECT_EQ(right->getDecompile(), std::string_view("2")) << "11.5.1: in[1:2]";
  }
  {
    // .y(in[3:4])
    const hldb::NamedArgument *const argument = getArgument(instance, "y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .y is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .y connects a part-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the part-select selects in";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: in[3:4] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of in[3:4] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of in[3:4] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("3")) << "11.5.1: in[3:4]";
    EXPECT_EQ(right->getDecompile(), std::string_view("4")) << "11.5.1: in[3:4]";
  }
  {
    // .z(in[5:6])
    const hldb::NamedArgument *const argument = getArgument(instance, "z");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .z is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .z is a connection by name";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .z connects a part-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the part-select selects in";
    ASSERT_NE(select->getRange(), nullptr) << "11.5.1: in[5:6] has a range";
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "11.5.1: the left bound of in[5:6] is a constant";
    ASSERT_NE(right, nullptr) << "11.5.1: the right bound of in[5:6] is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("5")) << "11.5.1: in[5:6]";
    EXPECT_EQ(right->getDecompile(), std::string_view("6")) << "11.5.1: in[5:6]";
  }
  {
    // .clk(in[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .clk connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: in[0]";
  }
  {
    // .A(in[7])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .A connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[7] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("7")) << "11.5.1: in[7]";
  }
  {
    // .B(B)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(expected, nullptr) << "'B' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net B";
  }
}

// 6.7, 6.8: testbench.v lines 2-6, 'reg [0:7] in;', 'wire patt_B;', 'wire B;', 'wire x,y,z,A;'
TEST_F(YosysTestsWriteSmvLogicTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("patt_B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'patt_B' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: patt_B is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("patt_B", module->getVariables()), nullptr)
        << "6.5: patt_B is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'B' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: B is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("B", module->getVariables()), nullptr)
        << "6.5: B is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("x", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'x' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: x is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("x", module->getVariables()), nullptr)
        << "6.5: x is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("y", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'y' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: y is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("y", module->getVariables()), nullptr)
        << "6.5: y is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("z", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'z' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: z is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("z", module->getVariables()), nullptr)
        << "6.5: z is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: A is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: in is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
}

// 10.3.2: testbench.v lines 29-33, 'assign patt_B = ...;', 'assign x = in[1:2];', ...,
// 'assign A = in[7];'
TEST_F(YosysTestsWriteSmvLogicTest, TestbenchContinuousAssignments) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: testbench has no continuous assignment";
  EXPECT_EQ(module->getContAssigns()->size(), 5u) << "10.3.2: testbench has 5 continuous assignments";
}

// 23.3.2.2: testbench.v line 36, 'assert_comb out_test(.A(patt_B), .B(B));'
TEST_F(YosysTestsWriteSmvLogicTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("out_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'out_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'out_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_comb")) << "23.3.2: out_test is an instance of assert_comb";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_comb is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: out_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .A(patt_B)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("patt_B", module->getNets());
    ASSERT_NE(expected, nullptr) << "'patt_B' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net patt_B";
  }
  {
    // .B(B)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(expected, nullptr) << "'B' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net B";
  }
}

// 9.2.1: testbench.v lines 8-18, one initial procedure.
TEST_F(YosysTestsWriteSmvLogicTest, TestbenchProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"testbench", 1, 0},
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

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always procedure.
TEST_F(YosysTestsWriteSmvLogicTest, CheckerModules) {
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
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
