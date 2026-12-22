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

// An instance of an undefined module, connected by name (IEEE 1800-2023 Sec 23.3.2):
//
//   `default_nettype none
//   module top;
//     reg clock, clear; reg [7:0] dataIn; wire check1, check2; wire [63:0] checkData;
//     Example dut(.clock(clock), .clear(clear), .dataIn(dataIn), .check1(check1), .check2(check2),
//                 .checkData(checkData));   // line 11
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for Example at line 11.
// Every name is declared, so `default_nettype none causes no error (Sec 22.8).
//
// Source: tests/Zachjs/relong/functions_tb.v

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

class FunctionsTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "functions_tb_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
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

TEST_F(FunctionsTbVTest, ReportsUnsupportedTypespec) {
  // line 11: Example dut(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Example"), 11, 5), nullptr)
      << "Example at line 11";
}

TEST_F(FunctionsTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectWire(top, "check1", 1);
  expectWire(top, "check2", 1);
  expectWire(top, "checkData", 64);
  expectVariable(top, "clock", 1);
  expectVariable(top, "clear", 1);
  expectVariable(top, "dataIn", 8);
}

TEST_F(FunctionsTbVTest, InstanceDut) {
  // line 11
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'dut' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'dut' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("Example"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 6u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clock");
    ASSERT_NE(argument, nullptr) << ".clock not connected";
    EXPECT_TRUE(argument->getConnByName()) << "clock";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clock", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'clock' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".clock(clock)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clear");
    ASSERT_NE(argument, nullptr) << ".clear not connected";
    EXPECT_TRUE(argument->getConnByName()) << "clear";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clear", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'clear' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".clear(clear)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "dataIn");
    ASSERT_NE(argument, nullptr) << ".dataIn not connected";
    EXPECT_TRUE(argument->getConnByName()) << "dataIn";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("dataIn", top->getVariables());
    ASSERT_NE(expected, nullptr) << "'dataIn' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << ".dataIn(dataIn)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "check1");
    ASSERT_NE(argument, nullptr) << ".check1 not connected";
    EXPECT_TRUE(argument->getConnByName()) << "check1";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("check1", top->getNets());
    ASSERT_NE(expected, nullptr) << "'check1' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".check1(check1)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "check2");
    ASSERT_NE(argument, nullptr) << ".check2 not connected";
    EXPECT_TRUE(argument->getConnByName()) << "check2";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("check2", top->getNets());
    ASSERT_NE(expected, nullptr) << "'check2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".check2(check2)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "checkData");
    ASSERT_NE(argument, nullptr) << ".checkData not connected";
    EXPECT_TRUE(argument->getConnByName()) << "checkData";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("checkData", top->getNets());
    ASSERT_NE(expected, nullptr) << "'checkData' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".checkData(checkData)";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
