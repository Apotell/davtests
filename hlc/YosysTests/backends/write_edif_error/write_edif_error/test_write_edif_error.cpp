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

// Tests for tests/YosysTests/backends/write_edif_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a module top instantiating a black box bb, and a testbench.
// Source under test: tests/YosysTests/backends/common.v (58 lines),
// tests/YosysTests/backends/write_edif_error/top.v (41 lines),
// tests/YosysTests/backends/write_edif_error/testbench.v (37 lines); the lines checked are quoted with each
// test. (top2.v, top3.v and top4.v in the same directory are alternative definitions of top and bb, each a
// separate input to the original flow, and are not compiled.)
// Checked:
//   - 23.2.2.1: the ports of top and bb; 5.12: bb carries the attribute black_box
//   - 23.3.2: top.v line 29, 'bb ubb (cin,y,x,bb_out);' is an instance of bb
//   - 23.3.2.2: testbench.v, uut connects top by name: bit-selects of in and the nets out and carryout
//   - 6.7, 6.8: the declarations of testbench and the initializers of patt_out and patt_carry_out
//   - common.v: the checker modules assert_equal, assert_dff, assert_tri, assert_Z, assert_comb take inputs and
//     hold one always procedure

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsWriteEdifErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_edif_error.hlc"}); }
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

// 23.2.2.1: top.v lines 1-9, 'module top ( input x, input y, input cin, output reg A, output reg cout );'
TEST_F(YosysTestsWriteEdifErrorTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"x", vpiInput}, {"y", vpiInput}, {"cin", vpiInput}, {"A", vpiOutput}, {"cout", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: top has no port";
  ASSERT_EQ(module->getPorts()->size(), 5u) << "23.2.2: top has 5 ports";
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " of top";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2.1: the direction of " << expected[i].m_name;
  }
  // 23.2.2.1, 6.5: 'output reg' declares a variable port.
  for (std::string_view name : {"A", "cout"}) {
    EXPECT_NE(hldb::findByName<hldb::Variable>(name, module->getVariables()), nullptr)
        << "6.5: " << name << " is a variable";
  }
  // 6.7: line 11, 'wire bb_out;'
  EXPECT_NE(hldb::findByName<hldb::Net>("bb_out", module->getNets()), nullptr) << "6.7: bb_out is a net";
}

// 23.3.2: top.v line 29, 'bb ubb (cin,y,x,bb_out);'
TEST_F(YosysTestsWriteEdifErrorTest, TopBlackBoxInstance) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("ubb", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'ubb' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'ubb' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("bb")) << "23.3.2: ubb is an instance of bb";
  EXPECT_EQ(type->getModule(), getModule("bb")) << "23.3.2: ubb binds to the definition of bb";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: ubb has no connection";
  EXPECT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.1: 4 connections by order";
}

// 23.2.2.3, 5.12: top.v lines 33-37, '(* black_box *) module bb(in1, in2, clk, out1); input in1; input in2;
// input clk; output reg out1;'
TEST_F(YosysTestsWriteEdifErrorTest, BlackBoxPorts) {
  const hldb::Module *const module = getModule("bb");
  ASSERT_NE(module, nullptr) << "23.2: module 'bb' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"in1", vpiInput}, {"in2", vpiInput}, {"clk", vpiInput}, {"out1", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: bb has no port";
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: bb has 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " of bb";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2.3: the direction of " << expected[i].m_name;
  }
  EXPECT_NE(hldb::findByName<hldb::Variable>("out1", module->getVariables()), nullptr)
      << "6.5: 'output reg out1' declares a variable";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("black_box", module->getAttributes()), nullptr)
      << "5.12: the attribute black_box is attached to the declaration of bb";
}

// 23.3.2.2: testbench.v lines 21-27, 'top uut (.x(in[0]), .y(in[1]), .cin(in[2]), .A(out),
// .cout(carryout));'
TEST_F(YosysTestsWriteEdifErrorTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_EQ(type->getModule(), getModule("top")) << "23.3.2: uut binds to the definition of top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2.2: 5 connections by name";
  {
    // .x(in[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "x");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .x is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .x is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .x connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: in[0]";
  }
  {
    // .y(in[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .y is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .y connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[1] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("1")) << "11.5.1: in[1]";
  }
  {
    // .cin(in[2])
    const hldb::NamedArgument *const argument = getArgument(instance, "cin");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .cin is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .cin is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .cin connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[2] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("2")) << "11.5.1: in[2]";
  }
  {
    // .A(out)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(expected, nullptr) << "'out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net out";
  }
  {
    // .cout(carryout)
    const hldb::NamedArgument *const argument = getArgument(instance, "cout");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .cout is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .cout is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("carryout", module->getNets());
    ASSERT_NE(expected, nullptr) << "'carryout' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .cout connects the net carryout";
  }
}

// 6.7, 6.8: testbench.v lines 2-7, 'reg [2:0] in;', 'reg patt_out = 0;', 'reg patt_carry_out = 0;',
// 'wire out;', 'wire carryout;'
TEST_F(YosysTestsWriteEdifErrorTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: out is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("carryout", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'carryout' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: carryout is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("carryout", module->getVariables()), nullptr)
        << "6.5: carryout is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u) << "6.9.1: in is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'patt_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: patt_out is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("patt_out", module->getNets()), nullptr)
        << "6.5: patt_out is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("patt_carry_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'patt_carry_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: patt_carry_out is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("patt_carry_out", module->getNets()), nullptr)
        << "6.5: patt_carry_out is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2-5, 'reg [2:0] in;', 'reg patt_out = 0;', 'reg patt_carry_out = 0;'
TEST_F(YosysTestsWriteEdifErrorTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'patt_out' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: patt_out has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: patt_out is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("patt_carry_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'patt_carry_out' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: patt_carry_out has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: patt_carry_out is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'in' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: in is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v line 34, 'assert_comb out_test(.A(patt_out), .B(out));'
TEST_F(YosysTestsWriteEdifErrorTest, TestbenchOutChecker) {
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
    // .A(patt_out)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'patt_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .A connects the variable patt_out";
  }
  {
    // .B(out)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(expected, nullptr) << "'out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net out";
  }
}

// 23.3.2.2: testbench.v line 35, 'assert_comb carry_test(.A(patt_carry_out), .B(carryout));'
TEST_F(YosysTestsWriteEdifErrorTest, TestbenchCarryChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("carry_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'carry_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'carry_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_comb")) << "23.3.2: carry_test is an instance of assert_comb";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_comb is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: carry_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .A(patt_carry_out)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("patt_carry_out", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'patt_carry_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .A connects the variable patt_carry_out";
  }
  {
    // .B(carryout)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("carryout", module->getNets());
    ASSERT_NE(expected, nullptr) << "'carryout' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .B connects the net carryout";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always procedure.
TEST_F(YosysTestsWriteEdifErrorTest, CheckerModules) {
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
