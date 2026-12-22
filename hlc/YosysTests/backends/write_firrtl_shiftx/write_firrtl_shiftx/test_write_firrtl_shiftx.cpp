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

// Tests for tests/YosysTests/backends/write_firrtl_shiftx
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a module top that indexes a lookup table, and a testbench.
// Source under test: tests/YosysTests/backends/common.v (58 lines),
// tests/YosysTests/backends/write_firrtl_shiftx/top.v (23 lines),
// tests/YosysTests/backends/write_firrtl_shiftx/testbench.v (39 lines); the lines checked are quoted with each
// test. (top_clean.v in the same directory is an alternative definition of top and is not compiled.)
// Checked:
//   - 23.2.2.1, 23.2.2.3: the ports a and y of top, signed nets declared in non-ANSI style
//   - 6.8, 6.11: the variables i, j and lut of top
//   - 23.3.2.2: testbench.v, uut connects top by name to in and out (23.3.3.8: the unsigned in and out may
//     connect to the signed ports; the sign does not cross the hierarchy)
//   - 6.7, 6.8, 6.11: the declarations of testbench, i and j integers
//   - common.v: the checker modules assert_equal, assert_dff, assert_tri, assert_Z, assert_comb take inputs and
//     hold one always procedure

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsWriteFirrtlShiftxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_firrtl_shiftx.hlc"}); }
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

// 23.2.2.1, 23.2.2.3: top.v lines 4-7, 'module top(a, y);', 'input signed [4:0] a;', 'output signed y;'
TEST_F(YosysTestsWriteFirrtlShiftxTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: top has no port";
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: top has 2 ports";
  EXPECT_EQ(module->getPorts()->at(0)->getName(), std::string_view("a")) << "23.2.2: port 0 of top";
  EXPECT_EQ(module->getPorts()->at(0)->getDirection(), vpiInput) << "23.2.2.1: a is an input";
  EXPECT_EQ(module->getPorts()->at(1)->getName(), std::string_view("y")) << "23.2.2: port 1 of top";
  EXPECT_EQ(module->getPorts()->at(1)->getDirection(), vpiOutput) << "23.2.2.1: y is an output";
  {
    // 23.2.2.1: a port declared without a net or variable type is a net (the default net type, wire).
    const hldb::Net *const net = hldb::findByName<hldb::Net>("a", module->getNets());
    ASSERT_NE(net, nullptr) << "23.2.2.1: net 'a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 5u) << "6.9.1: a is 5 bits wide";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(net))) << "6.9.1: a is declared signed";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("y", module->getNets());
    ASSERT_NE(net, nullptr) << "23.2.2.1: net 'y' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: y is 1 bit wide";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(net))) << "6.9.1: y is declared signed";
  }
}

// 6.8, 6.11: top.v lines 9-10, 'integer signed i = 0, j = 0;', 'reg signed [31:0] lut;'
TEST_F(YosysTestsWriteFirrtlShiftxTest, TopVariables) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  for (std::string_view name : {"i", "j"}) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.11: variable '" << name << "' not found";
    const hldb::Typespec *const typespec = hldb::getTypespec(variable);
    ASSERT_NE(typespec, nullptr) << "6.11: " << name << " has no type";
    EXPECT_EQ(typespec->getAnyType(), hldb::AnyType::IntegerTypespec) << "6.11: " << name << " is an integer";
    EXPECT_TRUE(hldb::getSigned(typespec)) << "6.11: an integer is signed";
  }
  const hldb::Variable *const lut = hldb::findByName<hldb::Variable>("lut", module->getVariables());
  ASSERT_NE(lut, nullptr) << "6.8: variable 'lut' not found";
  EXPECT_EQ(hldb::getBitWidth(lut).value_or(0), 32u) << "6.9.1: lut is 32 bits wide";
  EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(lut))) << "6.9.1: lut is signed";
}

// 23.3.2.2: testbench.v lines 18-21, 'top uut (.a(in), .y(out));'
TEST_F(YosysTestsWriteFirrtlShiftxTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_EQ(type->getModule(), getModule("top")) << "23.3.2: uut binds to the definition of top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .a(in)
    const hldb::NamedArgument *const argument = getArgument(instance, "a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .a is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .a connects the variable in";
  }
  {
    // .y(out)
    const hldb::NamedArgument *const argument = getArgument(instance, "y");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .y is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .y is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(expected, nullptr) << "'out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .y connects the net out";
  }
}

// 6.7, 6.8: testbench.v lines 2, 16 and 24, 'reg [4:0] in;', 'wire out,y;', 'reg [31:0] lut;'
TEST_F(YosysTestsWriteFirrtlShiftxTest, TestbenchDeclarations) {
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("y", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'y' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: y is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("y", module->getVariables()), nullptr)
        << "6.5: y is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 5u) << "6.9.1: in is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("lut", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'lut' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: lut is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("lut", module->getNets()), nullptr) << "6.5: lut is a variable, not a net";
  }
}

// 6.11: testbench.v line 23, 'integer i, j;' -- integer is a 32-bit signed 4-state type
TEST_F(YosysTestsWriteFirrtlShiftxTest, TestbenchIntegers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  for (std::string_view name : {"i", "j"}) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.11: variable '" << name << "' not found";
    const hldb::Typespec *const typespec = hldb::getTypespec(variable);
    ASSERT_NE(typespec, nullptr) << "6.11: " << name << " has no type";
    EXPECT_EQ(typespec->getAnyType(), hldb::AnyType::IntegerTypespec) << "6.11: " << name << " is an integer";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.11: an integer is 32 bits wide";
    EXPECT_TRUE(hldb::getSigned(typespec)) << "6.11: an integer is signed";
  }
}

// 23.3.2.2: testbench.v line 37, 'assert_comb out_test(.A(y), .B(out));'
TEST_F(YosysTestsWriteFirrtlShiftxTest, TestbenchChecker) {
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
    // .A(y)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("y", module->getNets());
    ASSERT_NE(expected, nullptr) << "'y' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net y";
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

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always procedure.
TEST_F(YosysTestsWriteFirrtlShiftxTest, CheckerModules) {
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
