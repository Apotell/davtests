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

// Parameterized instances of undefined modules (IEEE 1800-2023 Sec 23.3.2, Sec 23.10.2):
//
//   `default_nettype none
//   module top;
//     reg [1:0] index; reg [7:0] element; wire [31:0] arrayData; reg enable, clock, clear;
//     Array #(.ELEMENTS(4), .WIDTH(8)) arrayInstance(.index(index), ..., .enable(enable));   // line 9
//     wire [7:0] result;
//     ArrayOrReduction #(.SIZE(4), .WIDTH(8)) reduction(.inputs(arrayData), .result(result));  // line 19
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for Array (line 9) and ArrayOrReduction (line 19).
//
// Source: tests/Zachjs/relong/array_tb.v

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
#include <hldb/param_assign.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ArrayTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "array_tb_v.hlc"}); }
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
  // The variable 'name' of 'module', 'width' bits wide.
  static void expectVariable(const hldb::Module *module, std::string_view name, uint64_t width) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), width) << name;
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

TEST_F(ArrayTbVTest, ReportsUnsupportedTypespec) {
  // line 9:  Array #(.ELEMENTS(4), .WIDTH(8)) arrayInstance(
  // line 19: ArrayOrReduction #(.SIZE(4), .WIDTH(8)) reduction(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Array"), 9, 5), nullptr) << "Array at line 9";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ArrayOrReduction"), 19, 5), nullptr)
      << "ArrayOrReduction at line 19";
}

TEST_F(ArrayTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "arrayData", 32);
  expectWire(top, "result", 8);
  expectVariable(top, "index", 2);
  expectVariable(top, "element", 8);
  expectVariable(top, "enable", 1);
  expectVariable(top, "clock", 1);
  expectVariable(top, "clear", 1);
}

TEST_F(ArrayTbVTest, InstanceArray) {
  // lines 9-16
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("arrayInstance", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'arrayInstance' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'arrayInstance' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("Array"));
  ASSERT_NE(instance->getArguments(), nullptr);
  EXPECT_EQ(instance->getArguments()->size(), 6u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "index");
    ASSERT_NE(argument, nullptr) << ".index not connected";
    EXPECT_TRUE(argument->getConnByName()) << "index";
    EXPECT_NE(hldb::getActual<hldb::Variable>(argument->getHighConn()), nullptr) << ".index(index)";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()),
              hldb::findByName<hldb::Variable>("index", top->getVariables()))
        << ".index(index)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "element");
    ASSERT_NE(argument, nullptr) << ".element not connected";
    EXPECT_TRUE(argument->getConnByName()) << "element";
    EXPECT_NE(hldb::getActual<hldb::Variable>(argument->getHighConn()), nullptr) << ".element(element)";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()),
              hldb::findByName<hldb::Variable>("element", top->getVariables()))
        << ".element(element)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "array");
    ASSERT_NE(argument, nullptr) << ".array not connected";
    EXPECT_TRUE(argument->getConnByName()) << "array";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".array(arrayData)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()),
              hldb::findByName<hldb::Net>("arrayData", top->getNets()))
        << ".array(arrayData)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clock");
    ASSERT_NE(argument, nullptr) << ".clock not connected";
    EXPECT_TRUE(argument->getConnByName()) << "clock";
    EXPECT_NE(hldb::getActual<hldb::Variable>(argument->getHighConn()), nullptr) << ".clock(clock)";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()),
              hldb::findByName<hldb::Variable>("clock", top->getVariables()))
        << ".clock(clock)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "clear");
    ASSERT_NE(argument, nullptr) << ".clear not connected";
    EXPECT_TRUE(argument->getConnByName()) << "clear";
    EXPECT_NE(hldb::getActual<hldb::Variable>(argument->getHighConn()), nullptr) << ".clear(clear)";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()),
              hldb::findByName<hldb::Variable>("clear", top->getVariables()))
        << ".clear(clear)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "enable");
    ASSERT_NE(argument, nullptr) << ".enable not connected";
    EXPECT_TRUE(argument->getConnByName()) << "enable";
    EXPECT_NE(hldb::getActual<hldb::Variable>(argument->getHighConn()), nullptr) << ".enable(enable)";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()),
              hldb::findByName<hldb::Variable>("enable", top->getVariables()))
        << ".enable(enable)";
  }
}

TEST_F(ArrayTbVTest, InstanceReduction) {
  // lines 19-22
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("reduction", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'reduction' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'reduction' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("ArrayOrReduction"));
  ASSERT_NE(instance->getArguments(), nullptr);
  EXPECT_EQ(instance->getArguments()->size(), 2u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "inputs");
    ASSERT_NE(argument, nullptr) << ".inputs not connected";
    EXPECT_TRUE(argument->getConnByName()) << "inputs";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".inputs(arrayData)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()),
              hldb::findByName<hldb::Net>("arrayData", top->getNets()))
        << ".inputs(arrayData)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "result");
    ASSERT_NE(argument, nullptr) << ".result not connected";
    EXPECT_TRUE(argument->getConnByName()) << "result";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".result(result)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()),
              hldb::findByName<hldb::Net>("result", top->getNets()))
        << ".result(result)";
  }
}

TEST_F(ArrayTbVTest, ParameterOverrides) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>("arrayInstance", top->getRefInstances());
    ASSERT_NE(instance, nullptr);
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr);
    ASSERT_NE(type->getParamAssigns(), nullptr);
    ASSERT_EQ(type->getParamAssigns()->size(), 2u);
    {
      const hldb::ParamAssign *const assign = type->getParamAssigns()->at(0);
      EXPECT_TRUE(assign->getConnByName());
      const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
      ASSERT_NE(lhs, nullptr);
      EXPECT_EQ(lhs->getName(), std::string_view("ELEMENTS"));
      const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
      ASSERT_NE(rhs, nullptr) << "ELEMENTS";
      EXPECT_EQ(rhs->getDecompile(), std::string_view("4"));
    }
    {
      const hldb::ParamAssign *const assign = type->getParamAssigns()->at(1);
      EXPECT_TRUE(assign->getConnByName());
      const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
      ASSERT_NE(lhs, nullptr);
      EXPECT_EQ(lhs->getName(), std::string_view("WIDTH"));
      const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
      ASSERT_NE(rhs, nullptr) << "WIDTH";
      EXPECT_EQ(rhs->getDecompile(), std::string_view("8"));
    }
  }
  {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("reduction", top->getRefInstances());
    ASSERT_NE(instance, nullptr);
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr);
    ASSERT_NE(type->getParamAssigns(), nullptr);
    ASSERT_EQ(type->getParamAssigns()->size(), 2u);
    {
      const hldb::ParamAssign *const assign = type->getParamAssigns()->at(0);
      EXPECT_TRUE(assign->getConnByName());
      const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
      ASSERT_NE(lhs, nullptr);
      EXPECT_EQ(lhs->getName(), std::string_view("SIZE"));
      const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
      ASSERT_NE(rhs, nullptr) << "SIZE";
      EXPECT_EQ(rhs->getDecompile(), std::string_view("4"));
    }
    {
      const hldb::ParamAssign *const assign = type->getParamAssigns()->at(1);
      EXPECT_TRUE(assign->getConnByName());
      const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
      ASSERT_NE(lhs, nullptr);
      EXPECT_EQ(lhs->getName(), std::string_view("WIDTH"));
      const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
      ASSERT_NE(rhs, nullptr) << "WIDTH";
      EXPECT_EQ(rhs->getDecompile(), std::string_view("8"));
    }
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
