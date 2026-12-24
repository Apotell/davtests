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

// Tests for tests/YosysTests/frontends/read_aiger_logic
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of a half adder read from AIGER.
// Source under test: tests/YosysTests/frontends/common.v (47 lines),
// tests/YosysTests/frontends/read_aiger_logic/testbench.v (32 lines); the lines checked are quoted with each
// test.
// (The module top that testbench instantiates is written by Yosys from aiger.aiger (AIGER); there is no
// Verilog definition of top, so it is not compiled and uut is checked as written.)
// Checked:
//   - 6.7, 6.8: the variable in (2 bits) and the nets pat, pat1, c, s of testbench
//   - 23.3.2.2, 11.5.1: uut is an instance of top connected by name to c, s, in[0] and in[1]
//   - 10.3.2, 11.4.8, 11.5.1: pat is driven by in[1] ^ in[0], pat1 by in[1] & in[0], operands in that order
//   - 9.2.1: testbench has one initial procedure
//   - 23.3.2.2: out_test and out1_test are instances of assert_comb
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb take inputs and hold one always
//     procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsReadAigerLogicTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_aiger_logic.hlc"}); }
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

// 6.7, 6.8: testbench.v lines 2-5, 'reg [0:1] in;', 'wire pat,pat1;', 'wire c,s;'
TEST_F(YosysTestsReadAigerLogicTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pat", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pat' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: pat is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pat", module->getVariables()), nullptr)
        << "6.5: pat is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pat1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pat1' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: pat1 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pat1", module->getVariables()), nullptr)
        << "6.5: pat1 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("c", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'c' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: c is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("c", module->getVariables()), nullptr)
        << "6.5: c is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("s", module->getNets());
    ASSERT_NE(net, nullptr) << "net 's' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: s is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("s", module->getVariables()), nullptr)
        << "6.5: s is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "6.9.1: in is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
}

// 23.3.2.2: testbench.v lines 19-24, 'top uut ( .c(c), .s(s), .x(in[0]), .y(in[1]) );'
TEST_F(YosysTestsReadAigerLogicTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  ASSERT_NE(instance->getTypespec(), nullptr) << "23.3.2: uut names no module";
  EXPECT_EQ(instance->getTypespec()->getName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.2: 4 connections by name";
  {
    // .c(c)
    const hldb::NamedArgument *const argument = getArgument(instance, "c");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .c is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .c is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("c", module->getNets());
    ASSERT_NE(expected, nullptr) << "'c' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .c connects the net c";
  }
  {
    // .s(s)
    const hldb::NamedArgument *const argument = getArgument(instance, "s");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .s is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .s is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("s", module->getNets());
    ASSERT_NE(expected, nullptr) << "'s' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .s connects the net s";
  }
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
}

// 10.3.2, 11.4.8: testbench.v lines 26-27, 'assign pat = in[1] ^ in[0];', 'assign pat1 = in[1] & in[0];'
TEST_F(YosysTestsReadAigerLogicTest, TestbenchContinuousAssignments) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: testbench has no continuous assignment";
  ASSERT_EQ(module->getContAssigns()->size(), 2u) << "10.3.2: testbench has two continuous assignments";
  struct Expected {
    std::string_view m_net;
    int32_t m_op;
  };
  for (const Expected &e : {Expected{"pat", vpiBitXorOp}, Expected{"pat1", vpiBitAndOp}}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(e.m_net, module->getNets());
    ASSERT_NE(net, nullptr) << "6.7: the net " << e.m_net << " is not declared";
    const hldb::ContAssign *found = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (hldb::getActual<hldb::Net>(assign->getLhs()) == net) found = assign;
    }
    ASSERT_NE(found, nullptr) << "10.3.2: no continuous assignment drives " << e.m_net;
    const hldb::Operation *const operation = found->getRhs<hldb::Operation>();
    ASSERT_NE(operation, nullptr) << "11.4.8: the value of " << e.m_net << " is an operation";
    EXPECT_EQ(operation->getOpType(), e.m_op) << "11.4.8: the operator that drives " << e.m_net;
    ASSERT_NE(operation->getOperands(), nullptr) << "11.4.8: the operation has no operand";
    ASSERT_EQ(operation->getOperands()->size(), 2u) << "11.4.8: a binary operator on in[1] and in[0]";
    const hldb::Variable *const in = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(in, nullptr) << "6.8: the variable in is not declared";
    struct Operand {
      size_t m_index;
      std::string_view m_bit;
    };
    for (const Operand &o : {Operand{0, "1"}, Operand{1, "0"}}) {
      const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(operation->getOperands()->at(o.m_index));
      ASSERT_NE(select, nullptr) << "11.5.1: operand " << o.m_index << " of " << e.m_net << " is a bit-select";
      EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), in) << "11.5.1: the bit-select selects in";
      const hldb::Constant *const index = select->getIndex<hldb::Constant>();
      ASSERT_NE(index, nullptr) << "11.5.1: the index of operand " << o.m_index << " is a constant";
      EXPECT_EQ(index->getDecompile(), o.m_bit)
          << "11.5.1: operand " << o.m_index << " of " << e.m_net << " is in[" << o.m_bit << "]";
    }
  }
}

// 9.2.1: testbench.v line 7, one initial procedure and no always procedure.
TEST_F(YosysTestsReadAigerLogicTest, TestbenchProcedures) {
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

// 23.3.2.2: testbench.v line 29, 'assert_comb out_test(.A(pat), .B(s));'
TEST_F(YosysTestsReadAigerLogicTest, TestbenchCheckerS) {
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
    // .A(pat)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("pat", module->getNets());
    ASSERT_NE(expected, nullptr) << "'pat' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net pat";
  }
  {
    // .B(s)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("s", module->getNets());
    ASSERT_NE(expected, nullptr) << "'s' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net s";
  }
}

// 23.3.2.2: testbench.v line 30, 'assert_comb out1_test(.A(pat1), .B(c));'
TEST_F(YosysTestsReadAigerLogicTest, TestbenchCheckerC) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("out1_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'out1_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'out1_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_comb")) << "23.3.2: out1_test is an instance of assert_comb";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_comb is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: out1_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .A(pat1)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("pat1", module->getNets());
    ASSERT_NE(expected, nullptr) << "'pat1' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net pat1";
  }
  {
    // .B(c)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .B is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("c", module->getNets());
    ASSERT_NE(expected, nullptr) << "'c' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .B connects the net c";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsReadAigerLogicTest, CheckerModules) {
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
