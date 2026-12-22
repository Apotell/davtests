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

// Tests for tests/YosysTests/architecture/xilinx_srl
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: shift registers with non-ANSI signed ports, and a testbench.
// Source under test: tests/YosysTests/architecture/common.v (47 lines),
// tests/YosysTests/architecture/xilinx_srl/top.v (29 lines),
// tests/YosysTests/architecture/xilinx_srl/testbench.v (48 lines); the lines checked are quoted with each
// test.
// Checked:
//   - 23.3.3.8: testbench.v lines 22-23, the unsigned variables clk and in of testbench are connected to the
//     signed ports clk and in of top; the sign does not cross the hierarchy, and HLC warns:
//     SignedUnsignedPortConn, at clk and in
//   - 23.2.2.1: the non-ANSI list of ports of top and their directions
//   - 23.2.2.1, 6.8: 'output [7:0] out;' completed by 'reg signed [7:0] out;' is a signed 8-bit variable; 'input
//     signed clk, in;' declares signed nets
//   - 9.2.2: top has two always procedures
//   - 23.3.2.2: uut connects clk, in and out by name and leaves out1 unconnected
//   - common.v and testbench.v: the checker modules

#include <hlc/Events/EventType.h>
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
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsXilinxSrlTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "xilinx_srl.hlc"}); }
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

// 23.3.3.8: testbench.v lines 22-23, 'top uut ( .clk(clk), .in(in), ...' -- top.v line 9, 'input signed clk, in;'
TEST_F(YosysTestsXilinxSrlTest, ReportsSignedUnsignedPortConn) {
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("clk"), 22, 15), nullptr)
      << "23.3.3.8: the unsigned clk of testbench is connected to a signed port";
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("in"), 23, 15), nullptr)
      << "23.3.3.8: the unsigned in of testbench is connected to a signed port";
}

// 23.2.2.1: top.v lines 1-9, 'module top (out, out1, clk, in);' with 'output [7:0] out;',
// 'output [7:0] out1;', 'input signed clk, in;'
TEST_F(YosysTestsXilinxSrlTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"out", vpiOutput},
      {"out1", vpiOutput},
      {"clk", vpiInput},
      {"in", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.2.2.1, 6.8: top.v lines 7-11 -- 'output [7:0] out;' and 'reg signed [7:0] out;' declare one signed
// variable; 'input signed clk, in;' two signed nets.
TEST_F(YosysTestsXilinxSrlTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("out", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'out' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 8u) << "6.9.1: out is 8 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: out has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: out is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("out1", module->getVariables());
    ASSERT_NE(object, nullptr) << "6.5: 'out1' is not a variable";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 8u) << "6.9.1: out1 is 8 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: out1 has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: out1 is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'clk' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: clk has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: clk is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("in", module->getNets());
    ASSERT_NE(object, nullptr) << "6.5: 'in' is not a net";
    EXPECT_EQ(hldb::getBitWidth(object).value_or(0), 1u) << "6.9.1: in is 1 bits wide";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: in has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: in is signed";
  }
}

// 9.2.2: top.v lines 13-27, two 'always @(posedge clk)'.
TEST_F(YosysTestsXilinxSrlTest, TopProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"top", 0, 2},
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

// 23.3.2.2: testbench.v lines 22-24, 'top uut ( .clk(clk), .in(in), .out(f));' -- out1 is left
// unconnected.
TEST_F(YosysTestsXilinxSrlTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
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
    // .in(in)
    const hldb::NamedArgument *const argument = getArgument(instance, "in");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .in is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .in is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .in connects the variable in";
  }
  {
    // .out(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "out");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .out is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .out is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .out connects the net f";
  }
}

// 23.3.2.2: testbench.v line 33, 'assert_expr f_test(.clk(clk), .A(f[0]));'
TEST_F(YosysTestsXilinxSrlTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("f_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'f_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'f_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_expr")) << "23.3.2: f_test is an instance of assert_expr";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_expr is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: f_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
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
    // .A(f[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .A connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the bit-select selects f";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of f[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: f[0]";
  }
}

// 23.2.2, 9.2.2: common.v and testbench.v lines 38-48 -- each checker module takes inputs and holds
// one always procedure.
TEST_F(YosysTestsXilinxSrlTest, CheckerModules) {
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
    // module assert_expr(input clk, input A);
    const hldb::Module *const module = getModule("assert_expr");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_expr' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_expr has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_expr has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_expr";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_expr is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_expr has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_expr has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_expr is an always procedure";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
