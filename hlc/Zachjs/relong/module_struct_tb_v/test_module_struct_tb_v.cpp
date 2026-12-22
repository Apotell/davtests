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
//     reg [4:0] __input; wire [3:0] result;
//     Example dut(.a(__input[3:2]), .b(__input[1:0]), .result(result));   // line 8
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for Example at line 8.
// Every name is declared, so `default_nettype none causes no error (Sec 22.8).
//
// Source: tests/Zachjs/relong/module_struct_tb.v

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
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ModuleStructTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "module_struct_tb_v.hlc"}); }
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

TEST_F(ModuleStructTbVTest, ReportsUnsupportedTypespec) {
  // line 8: Example dut(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Example"), 8, 5), nullptr)
      << "Example at line 8";
}

TEST_F(ModuleStructTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  expectWire(top, "result", 4);
  expectVariable(top, "__input", 5);
}

TEST_F(ModuleStructTbVTest, InstanceDut) {
  // line 8
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'dut' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'dut' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("Example"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 3u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "result");
    ASSERT_NE(argument, nullptr) << ".result not connected";
    EXPECT_TRUE(argument->getConnByName()) << "result";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("result", top->getNets());
    ASSERT_NE(expected, nullptr) << "'result' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << ".result(result)";
  }
  {
    // .a(__input[3:2])
    const hldb::NamedArgument *const argument = getArgument(instance, "a");
    ASSERT_NE(argument, nullptr) << ".a not connected";
    EXPECT_TRUE(argument->getConnByName()) << "a";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << ".a is not connected to a part-select";
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("__input", top->getVariables());
    ASSERT_NE(variable, nullptr) << "'__input' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), variable);
    ASSERT_NE(select->getRange(), nullptr);
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr);
    EXPECT_EQ(left->getDecompile(), std::string_view("3"));
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(right, nullptr);
    EXPECT_EQ(right->getDecompile(), std::string_view("2"));
  }
  {
    // .b(__input[1:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "b");
    ASSERT_NE(argument, nullptr) << ".b not connected";
    EXPECT_TRUE(argument->getConnByName()) << "b";
    const hldb::PartSelect *const select = argument->getHighConn<hldb::PartSelect>();
    ASSERT_NE(select, nullptr) << ".b is not connected to a part-select";
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("__input", top->getVariables());
    ASSERT_NE(variable, nullptr) << "'__input' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), variable);
    ASSERT_NE(select->getRange(), nullptr);
    const hldb::Constant *const left = select->getRange()->getLeftExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr);
    EXPECT_EQ(left->getDecompile(), std::string_view("1"));
    const hldb::Constant *const right = select->getRange()->getRightExpr<hldb::Constant>();
    ASSERT_NE(right, nullptr);
    EXPECT_EQ(right->getDecompile(), std::string_view("0"));
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
