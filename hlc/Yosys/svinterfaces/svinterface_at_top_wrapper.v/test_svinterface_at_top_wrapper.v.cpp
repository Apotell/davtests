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

// Tests for tests/Yosys/svinterfaces/svinterface_at_top_wrapper.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a module with ANSI ports that instantiates, by name, a module not defined in this compilation.
// Checked:
//   - 'TopModule u_dut (...);' (line 19) names a module that is defined nowhere in the compilation, which is an
//     error (23.3.2): UnsupportedTypespec, at TopModule
//     (on purpose: no TopModule of the test suite has the ports named \interfaceInstanceAtTop.setting and so on;
//     such names exist only in the netlist a synthesis tool writes for svinterface_at_top.sv)
//   - The eleven ANSI ports, in list order, with their directions (23.2.2.2)
//   - An ANSI input declared with a data type but no port kind is a net of the default net type; an output
//     declared with an explicit data type is a variable (23.2.2.3)
//   - The connections by name of u_dut; the ports named by escaped identifiers are named without the backslash and
//     the terminating white space (5.6.1), e.g. interfaceInstanceAtTop.setting
// Not checked:
//   - The ports of TopModule, which is defined in a separate file of the test suite, not compiled here
//
// Source under test (line numbers match the .v file):
//    1  `timescale 1ns/10ps
//    2
//    3  module svinterface_at_top_wrapper(
//    4    input logic clk,
//    5    input logic rst,
//    6    output logic [21:0] outOther,
//    7    input logic [1:0] sig,
//    8    output logic [1:0] sig_out,
//    9    input logic flip,
//   10    output logic [15:0] passThrough,
//   11
//   12      input logic interfaceInstanceAtTop_setting,
//   13      output logic [2:0] interfaceInstanceAtTop_other_setting,
//   14      output logic [1:0] interfaceInstanceAtTop_mysig_out,
//   15      output logic [15:0] interfaceInstanceAtTop_passThrough
//   16    );
//   17
//   18
//   19    TopModule u_dut (
//   20      .clk(clk),
//   21      .rst(rst),
//   22      .outOther(outOther),
//   23      .sig(sig),
//   24      .flip(flip),
//   25      .passThrough(passThrough),
//   26      .\interfaceInstanceAtTop.setting (interfaceInstanceAtTop_setting),
//   27      .\interfaceInstanceAtTop.other_setting (interfaceInstanceAtTop_other_setting),
//   28      .\interfaceInstanceAtTop.mysig_out (interfaceInstanceAtTop_mysig_out),
//   29      .\interfaceInstanceAtTop.passThrough (interfaceInstanceAtTop_passThrough),
//   30      .sig_out(sig_out)
//   31    );
//   32
//   33  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysSvinterfaceAtTopWrapperVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "svinterface_at_top_wrapper.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("svinterface_at_top_wrapper", m_design->getAllModules());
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

// 23.3.2: line 19, 'TopModule u_dut (...);' -- TopModule is not defined in this compilation.
TEST_F(YosysSvinterfaceAtTopWrapperVTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("TopModule"), 19, 3), nullptr)
      << "23.3.2: the module TopModule instantiated at line 19 is not defined";
}

// 23.2.2.2: lines 3-16, the ANSI ports in declaration order.
TEST_F(YosysSvinterfaceAtTopWrapperVTest, PortsOfTheWrapper) {
  const hldb::Module *const module = getModule("svinterface_at_top_wrapper");
  ASSERT_NE(module, nullptr) << "module 'svinterface_at_top_wrapper' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"rst", vpiInput},
      {"outOther", vpiOutput},
      {"sig", vpiInput},
      {"sig_out", vpiOutput},
      {"flip", vpiInput},
      {"passThrough", vpiOutput},
      {"interfaceInstanceAtTop_setting", vpiInput},
      {"interfaceInstanceAtTop_other_setting", vpiOutput},
      {"interfaceInstanceAtTop_mysig_out", vpiOutput},
      {"interfaceInstanceAtTop_passThrough", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 11u) << "23.2.2: 11 ports";
  for (size_t i = 0; i < 11u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.2.2.3: 'input logic x' declares a net of type logic; 'output logic x' a variable.
TEST_F(YosysSvinterfaceAtTopWrapperVTest, InputsAreNetsOutputsAreVariables) {
  const hldb::Module *const module = getModule("svinterface_at_top_wrapper");
  ASSERT_NE(module, nullptr) << "module 'svinterface_at_top_wrapper' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rst is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "6.5: rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("sig", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'sig' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: sig is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("sig", module->getVariables()), nullptr)
        << "6.5: sig is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("flip", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'flip' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: flip is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("flip", module->getVariables()), nullptr)
        << "6.5: flip is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("interfaceInstanceAtTop_setting", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'interfaceInstanceAtTop_setting' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: interfaceInstanceAtTop_setting is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_setting", module->getVariables()), nullptr)
        << "6.5: interfaceInstanceAtTop_setting is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("outOther", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'outOther' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 22u) << "6.9.1: outOther is 22 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("outOther", module->getNets()), nullptr)
        << "6.5: outOther is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("sig_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'sig_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "6.9.1: sig_out is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("sig_out", module->getNets()), nullptr)
        << "6.5: sig_out is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("passThrough", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'passThrough' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: passThrough is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("passThrough", module->getNets()), nullptr)
        << "6.5: passThrough is a variable, not a net";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_other_setting", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'interfaceInstanceAtTop_other_setting' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u)
        << "6.9.1: interfaceInstanceAtTop_other_setting is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("interfaceInstanceAtTop_other_setting", module->getNets()), nullptr)
        << "6.5: interfaceInstanceAtTop_other_setting is a variable, not a net";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_mysig_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'interfaceInstanceAtTop_mysig_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "6.9.1: interfaceInstanceAtTop_mysig_out is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("interfaceInstanceAtTop_mysig_out", module->getNets()), nullptr)
        << "6.5: interfaceInstanceAtTop_mysig_out is a variable, not a net";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_passThrough", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'interfaceInstanceAtTop_passThrough' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u)
        << "6.9.1: interfaceInstanceAtTop_passThrough is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("interfaceInstanceAtTop_passThrough", module->getNets()), nullptr)
        << "6.5: interfaceInstanceAtTop_passThrough is a variable, not a net";
  }
}

// 23.3.2.2, 5.6.1: lines 19-31, each port of u_dut is connected by name.
TEST_F(YosysSvinterfaceAtTopWrapperVTest, InstanceUDut) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'u_dut' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'u_dut' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("TopModule")) << "23.3.2: u_dut is an instance of TopModule";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 11u) << "23.3.2: 11 port connections";
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << ".clk not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", top->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .clk(clk) connects clk";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << ".rst not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rst", top->getNets());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .rst(rst) connects rst";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "outOther");
    ASSERT_NE(argument, nullptr) << ".outOther not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .outOther is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("outOther", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'outOther' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .outOther(outOther) connects outOther";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "sig");
    ASSERT_NE(argument, nullptr) << ".sig not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .sig is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("sig", top->getNets());
    ASSERT_NE(expected, nullptr) << "'sig' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .sig(sig) connects sig";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "flip");
    ASSERT_NE(argument, nullptr) << ".flip not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .flip is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("flip", top->getNets());
    ASSERT_NE(expected, nullptr) << "'flip' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .flip(flip) connects flip";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "passThrough");
    ASSERT_NE(argument, nullptr) << ".passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .passThrough is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .passThrough(passThrough) connects passThrough";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop.setting is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("interfaceInstanceAtTop_setting", top->getNets());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop.setting(interfaceInstanceAtTop_setting) connects "
           "interfaceInstanceAtTop_setting";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.other_setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.other_setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop.other_setting is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_other_setting", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_other_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop.other_setting(interfaceInstanceAtTop_other_setting) connects "
           "interfaceInstanceAtTop_other_setting";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.mysig_out");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.mysig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop.mysig_out is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_mysig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_mysig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop.mysig_out(interfaceInstanceAtTop_mysig_out) connects "
           "interfaceInstanceAtTop_mysig_out";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.passThrough");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .interfaceInstanceAtTop.passThrough is a connection by name";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .interfaceInstanceAtTop.passThrough(interfaceInstanceAtTop_passThrough) connects "
           "interfaceInstanceAtTop_passThrough";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "sig_out");
    ASSERT_NE(argument, nullptr) << ".sig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .sig_out is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("sig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'sig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .sig_out(sig_out) connects sig_out";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
