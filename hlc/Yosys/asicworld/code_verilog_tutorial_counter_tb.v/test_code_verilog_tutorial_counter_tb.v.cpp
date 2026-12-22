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

// A testbench of the counter, connected by name (IEEE 1800-2023 Sec 23.3.2):
//
//   `define outfile "fake.log"
//   module testbench;
//     integer file;
//     reg clk = 0, reset = 0, enable = 0;
//     wire [3:0] count;
//     reg dut_error = 0;
//     counter U0 (.clk(clk), .reset(reset), .enable(enable), .count(count));   // lines 26-31
//     event reset_enable; event terminate_sim;                                 // lines 33-34
//     event reset_done;                                                        // line 57
//     reg [3:0] count_compare;
//
// The definition of counter (code_verilog_tutorial_counter.v) is compiled with the testbench, so U0 is an
// instance of module counter, and each named connection binds to the port of counter with that name
// (Sec 23.3.2.2):
//   module counter (clk, reset, enable, count);
//
// Source: tests/Yosys/asicworld/code_verilog_tutorial_counter_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/named_event.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysCounterTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "code_verilog_tutorial_counter_tb.v.hlc"}); }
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

TEST_F(YosysCounterTbVTest, VariableInitializers) {
  // lines 22, 24
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectInitializer(top, "clk", "0");
  expectInitializer(top, "reset", "0");
  expectInitializer(top, "enable", "0");
  expectInitializer(top, "dut_error", "0");
}

TEST_F(YosysCounterTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectWire(top, "count", 4);
  expectVariable(top, "clk", 1);
  expectVariable(top, "reset", 1);
  expectVariable(top, "enable", 1);
  expectVariable(top, "dut_error", 1);
  expectVariable(top, "count_compare", 4);
  expectVariable(top, "file", 32, hldb::AnyType::IntegerTypespec);
}

TEST_F(YosysCounterTbVTest, InstanceU0) {
  // lines 26-31
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("U0", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'U0' not found";
  const hldb::Module *const counter = hldb::findByDefName<hldb::Module>("counter", m_design->getAllModules());
  ASSERT_NE(counter, nullptr) << "module 'counter' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: U0 shall be an instance of a module";
  EXPECT_EQ(type->getDefName(), std::string_view("counter"));
  EXPECT_EQ(type->getModule(), counter) << "23.3.2: U0 is an instance of counter";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u);
  // 23.3.2.2: each named connection binds to the port of counter with that name.
  for (std::string_view formal : {"clk", "reset", "enable", "count"}) {
    const hldb::NamedArgument *const argument = getArgument(instance, formal);
    ASSERT_NE(argument, nullptr) << "." << formal << " not connected";
    const hldb::Port *const port = hldb::findByName<hldb::Port>(formal, counter->getPorts());
    ASSERT_NE(port, nullptr) << "port '" << formal << "' of counter not found";
    EXPECT_EQ(hldb::getActual<hldb::Port>(argument->getLowConn()), port) << "23.3.2.2: ." << formal;
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << ".clk not connected";
    EXPECT_TRUE(argument->getConnByName()) << "clk";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".clk(clk)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "reset");
    ASSERT_NE(argument, nullptr) << ".reset not connected";
    EXPECT_TRUE(argument->getConnByName()) << "reset";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("reset", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'reset' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".reset(reset)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "enable");
    ASSERT_NE(argument, nullptr) << ".enable not connected";
    EXPECT_TRUE(argument->getConnByName()) << "enable";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("enable", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'enable' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".enable(enable)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "count");
    ASSERT_NE(argument, nullptr) << ".count not connected";
    EXPECT_TRUE(argument->getConnByName()) << "count";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("count", top->getNets());
    ASSERT_NE(expected, nullptr) << "'count' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".count(count)";
  }
}

TEST_F(YosysCounterTbVTest, NamedEvents) {
  // lines 33, 34, 57: event reset_enable; event terminate_sim; event reset_done;
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  for (std::string_view name : {"reset_enable", "terminate_sim", "reset_done"}) {
    EXPECT_NE(hldb::findByName<hldb::NamedEvent>(name, top->getNamedEvents()), nullptr)
        << "event '" << name << "' not found";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
