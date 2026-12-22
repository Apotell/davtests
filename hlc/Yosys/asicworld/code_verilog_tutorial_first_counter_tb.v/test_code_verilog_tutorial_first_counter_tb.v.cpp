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

// A testbench of an undefined module, connected by position (IEEE 1800-2023 Sec 23.3.2):
//
//   `define outfile "foo.txt"
//   module testbench();
//     reg clock = 1, reset = 0, enable = 0;
//     wire [3:0] counter_out;
//     integer file;
//     first_counter U_counter (clock, reset, enable, counter_out);   // lines 32-37
// The ports are connected by position (Sec 23.3.2.1); with no definition the port names are unknown, so a
// connection carries no port name.
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for first_counter at line 32.
//
// Source: tests/Yosys/asicworld/code_verilog_tutorial_first_counter_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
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

class YosysFirstCounterTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "code_verilog_tutorial_first_counter_tb.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("testbench", m_design->getAllModules());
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
  // The variable 'name' of 'module' is declared with the initializer 'value'.
  static void expectInitializer(const hldb::Module *module, std::string_view name, std::string_view value) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << name << " has no constant initializer";
    EXPECT_EQ(init->getDecompile(), value) << name;
  }
};

TEST_F(YosysFirstCounterTbVTest, ReportsUnsupportedTypespec) {
  // line 32: first_counter ...(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("first_counter"), 32, 1), nullptr)
      << "first_counter at line 32";
}

TEST_F(YosysFirstCounterTbVTest, VariableInitializers) {
  // line 5
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectInitializer(top, "clock", "1");
  expectInitializer(top, "reset", "0");
  expectInitializer(top, "enable", "0");
}

TEST_F(YosysFirstCounterTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectWire(top, "counter_out", 4);
  expectVariable(top, "clock", 1);
  expectVariable(top, "reset", 1);
  expectVariable(top, "enable", 1);
  expectVariable(top, "file", 32, hldb::AnyType::IntegerTypespec);
}

TEST_F(YosysFirstCounterTbVTest, InstanceUCounter) {
  // lines 32-37
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("U_counter", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'U_counter' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'U_counter' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("first_counter"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u);
  {
    // Connection by position 0: clock.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clock", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'clock' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 0";
  }
  {
    // Connection by position 1: reset.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("reset", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'reset' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 1";
  }
  {
    // Connection by position 2: enable.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("enable", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'enable' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 2";
  }
  {
    // Connection by position 3: counter_out.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(3);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("counter_out", top->getNets());
    ASSERT_NE(expected, nullptr) << "'counter_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "position 3";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
