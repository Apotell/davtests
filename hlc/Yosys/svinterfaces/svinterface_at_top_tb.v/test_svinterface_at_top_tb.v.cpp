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

// A testbench of an undefined module, connected by name (IEEE 1800-2023 Sec 23.3.2):
//
//   module svinterface_at_top_tb;
//     logic clk; logic rst; logic [21:0] outOther; logic [1:0] sig; logic [1:0] sig_out;
//     logic flip; logic [15:0] passThrough; integer outfile;
//     logic interfaceInstanceAtTop_setting; logic [2:0] interfaceInstanceAtTop_other_setting;
//     logic [1:0] interfaceInstanceAtTop_mysig_out; logic [15:0] interfaceInstanceAtTop_passThrough;
//     TopModule u_dut (.clk(clk), ..., .interfaceInstanceAtTop_setting(interfaceInstanceAtTop_setting), ...,
//                      .sig_out(sig_out));   // line 21
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for TopModule at line 21.
//
// Source: tests/Yosys/svinterfaces/svinterface_at_top_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysSvinterfaceAtTopTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "svinterface_at_top_tb.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("svinterface_at_top_tb", m_design->getAllModules());
  }
  // The net 'name' of 'module': a wire of 'width' bits.
  static void expectWire(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << name << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), width) << name;
  }
  // The variable 'name' of 'module', 'width' bits wide, whose type is of class 'type'.
  static void expectVariable(const hldb::Module *module, std::string_view name, uint64_t width,
                             hldb::AnyType type = hldb::AnyType::LogicTypespec) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), width) << name;
    const hldb::Typespec *const typespec = hldb::getTypespec(variable);
    ASSERT_NE(typespec, nullptr) << name << " has no type";
    EXPECT_EQ(typespec->getAnyType(), type) << name;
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

TEST_F(YosysSvinterfaceAtTopTbVTest, ReportsUnsupportedTypespec) {
  // line 21: TopModule u_dut (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("TopModule"), 21, 3), nullptr)
      << "TopModule at line 21";
}

TEST_F(YosysSvinterfaceAtTopTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectVariable(top, "clk", 1);
  expectVariable(top, "rst", 1);
  expectVariable(top, "outOther", 22);
  expectVariable(top, "sig", 2);
  expectVariable(top, "sig_out", 2);
  expectVariable(top, "flip", 1);
  expectVariable(top, "passThrough", 16);
  expectVariable(top, "interfaceInstanceAtTop_setting", 1);
  expectVariable(top, "interfaceInstanceAtTop_other_setting", 3);
  expectVariable(top, "interfaceInstanceAtTop_mysig_out", 2);
  expectVariable(top, "interfaceInstanceAtTop_passThrough", 16);
  expectVariable(top, "outfile", 32, hldb::AnyType::IntegerTypespec);
}

TEST_F(YosysSvinterfaceAtTopTbVTest, InstanceUDut) {
  // lines 21-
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
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".clk(clk)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << ".rst not connected";
    EXPECT_TRUE(argument->getConnByName()) << "rst";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("rst", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".rst(rst)";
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
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("sig", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'sig' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".sig(sig)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "flip");
    ASSERT_NE(argument, nullptr) << ".flip not connected";
    EXPECT_TRUE(argument->getConnByName()) << "flip";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("flip", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'flip' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".flip(flip)";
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
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop_setting";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_setting", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop_setting(interfaceInstanceAtTop_setting)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_other_setting");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_other_setting not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop_other_setting";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_other_setting", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_other_setting' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop_other_setting(interfaceInstanceAtTop_other_setting)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_mysig_out");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_mysig_out not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop_mysig_out";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_mysig_out", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_mysig_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop_mysig_out(interfaceInstanceAtTop_mysig_out)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "interfaceInstanceAtTop_passThrough");
    ASSERT_NE(argument, nullptr) << ".interfaceInstanceAtTop_passThrough not connected";
    EXPECT_TRUE(argument->getConnByName()) << "interfaceInstanceAtTop_passThrough";
    const hldb::Variable *const expected =
        hldb::findByName<hldb::Variable>("interfaceInstanceAtTop_passThrough", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'interfaceInstanceAtTop_passThrough' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << ".interfaceInstanceAtTop_passThrough(interfaceInstanceAtTop_passThrough)";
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
