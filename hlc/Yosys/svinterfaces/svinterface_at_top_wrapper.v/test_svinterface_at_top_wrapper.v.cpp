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

// A module with ANSI ports that instantiates an undefined module by name (IEEE 1800-2023 Sec 23.2.2.2,
// Sec 23.3.2.2):
//
//   module svinterface_at_top_wrapper(
//     input logic clk, input logic rst, output logic [21:0] outOther, input logic [1:0] sig,
//     output logic [1:0] sig_out, input logic flip, output logic [15:0] passThrough,
//     input logic interfaceInstanceAtTop_setting, output logic [2:0] interfaceInstanceAtTop_other_setting,
//     output logic [1:0] interfaceInstanceAtTop_mysig_out, output logic [15:0] interfaceInstanceAtTop_passThrough);
//     TopModule u_dut (.clk(clk), ..., .\interfaceInstanceAtTop.setting (interfaceInstanceAtTop_setting), ...,
//                      .sig_out(sig_out));   // line 19
//   endmodule
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2). TopModule is defined in
// a separate file of the test suite, not compiled with this test:
// - UnsupportedTypespec for TopModule at line 19.
//
// An ANSI input port declared with a data type but no port kind is a net of the default net type, an
// output port declared with an explicit data type is a variable (Sec 23.2.2.3). The ports named by
// escaped identifiers are named without the backslash and the terminating white space (Sec 5.6.1).
//
// Source: tests/Yosys/svinterfaces/svinterface_at_top_wrapper.v

#include <hlc/Events/EventListener.h>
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
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysSvinterfaceAtTopWrapperVTest, ReportsUnsupportedTypespec) {
  // line 19: TopModule u_dut (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("TopModule"), 19, 3), nullptr)
      << "TopModule at line 19";
}

TEST_F(YosysSvinterfaceAtTopWrapperVTest, PortsOfTheWrapper) {
  // lines 3-16: the ANSI ports in declaration order (Sec 23.2.2.2).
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
  ASSERT_EQ(module->getPorts()->size(), 11u);
  for (size_t i = 0; i < 11u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "port " << i;
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << expected[i].m_name;
  }
}

TEST_F(YosysSvinterfaceAtTopWrapperVTest, InputsAreNetsOutputsAreVariables) {
  // input logic x: a net of logic type; output logic x: a variable (Sec 23.2.2.3).
  const hldb::Module *const module = getModule("svinterface_at_top_wrapper");
  ASSERT_NE(module, nullptr) << "module 'svinterface_at_top_wrapper' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "clk";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "rst";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("sig", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'sig' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "sig";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("sig", module->getVariables()), nullptr)
        << "sig is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("flip", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'flip' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "flip";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("flip", module->getVariables()), nullptr)
        << "flip is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("interfaceInstanceAtTop_setting", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'interfaceInstanceAtTop_setting' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "interfaceInstanceAtTop_setting";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_setting", module->getVariables()), nullptr)
        << "interfaceInstanceAtTop_setting is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("outOther", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'outOther' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 22u) << "outOther";
    EXPECT_EQ(hldb::findByName<hldb::Net>("outOther", module->getNets()), nullptr)
        << "outOther is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("sig_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'sig_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "sig_out";
    EXPECT_EQ(hldb::findByName<hldb::Net>("sig_out", module->getNets()), nullptr) << "sig_out is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("passThrough", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'passThrough' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "passThrough";
    EXPECT_EQ(hldb::findByName<hldb::Net>("passThrough", module->getNets()), nullptr)
        << "passThrough is a variable, not a net";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_other_setting", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'interfaceInstanceAtTop_other_setting' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u) << "interfaceInstanceAtTop_other_setting";
    EXPECT_EQ(hldb::findByName<hldb::Net>("interfaceInstanceAtTop_other_setting", module->getNets()), nullptr)
        << "interfaceInstanceAtTop_other_setting is a variable, not a net";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_mysig_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'interfaceInstanceAtTop_mysig_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "interfaceInstanceAtTop_mysig_out";
    EXPECT_EQ(hldb::findByName<hldb::Net>("interfaceInstanceAtTop_mysig_out", module->getNets()), nullptr)
        << "interfaceInstanceAtTop_mysig_out is a variable, not a net";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_passThrough", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'interfaceInstanceAtTop_passThrough' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "interfaceInstanceAtTop_passThrough";
    EXPECT_EQ(hldb::findByName<hldb::Net>("interfaceInstanceAtTop_passThrough", module->getNets()), nullptr)
        << "interfaceInstanceAtTop_passThrough is a variable, not a net";
  }
}

TEST_F(YosysSvinterfaceAtTopWrapperVTest, InstanceUDut) {
  // lines 19-31
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'u_dut' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'u_dut' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("TopModule"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 11u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << ".clk not connected";
    EXPECT_TRUE(argument->getConnByName()) << "clk";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", top->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".clk(clk)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << ".rst not connected";
    EXPECT_TRUE(argument->getConnByName()) << "rst";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rst", top->getNets());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".rst(rst)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "outOther");
    ASSERT_NE(argument, nullptr) << ".outOther not connected";
    EXPECT_TRUE(argument->getConnByName()) << "outOther";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("outOther", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'outOther' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".outOther(outOther)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "sig");
    ASSERT_NE(argument, nullptr) << ".sig not connected";
    EXPECT_TRUE(argument->getConnByName()) << "sig";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("sig", top->getNets());
    ASSERT_NE(expected, nullptr) << "'sig' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".sig(sig)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "flip");
    ASSERT_NE(argument, nullptr) << ".flip not connected";
    EXPECT_TRUE(argument->getConnByName()) << "flip";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("flip", top->getNets());
    ASSERT_NE(expected, nullptr) << "'flip' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".flip(flip)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "passThrough");
    ASSERT_NE(argument, nullptr) << ".passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "passThrough";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".passThrough(passThrough)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop.setting";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("interfaceInstanceAtTop_setting", top->getNets());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop.setting(interfaceInstanceAtTop_setting)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.other_setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.other_setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop.other_setting";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_other_setting", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_other_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop.other_setting(interfaceInstanceAtTop_other_setting)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.mysig_out");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.mysig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop.mysig_out";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_mysig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_mysig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop.mysig_out(interfaceInstanceAtTop_mysig_out)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop.passThrough");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop.passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop.passThrough";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop.passThrough(interfaceInstanceAtTop_passThrough)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "sig_out");
    ASSERT_NE(argument, nullptr) << ".sig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "sig_out";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("sig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'sig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".sig_out(sig_out)";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
