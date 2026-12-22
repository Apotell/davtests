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
//     reg [1:0] select; wire [11:0] data;
//     Example dut(.select(select), .data(data));   // line 9
//     reg [2:0] i;
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for Example at line 9.
//
// Source: tests/Zachjs/relong/case_tb.v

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
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class CaseTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "case_tb_v.hlc"}); }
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

TEST_F(CaseTbVTest, ReportsUnsupportedTypespec) {
  // line 9: Example dut(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Example"), 9, 5), nullptr)
      << "Example at line 9";
}

TEST_F(CaseTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "data", 12);
  expectVariable(top, "select", 2);
  expectVariable(top, "i", 3);
}

TEST_F(CaseTbVTest, InstanceDut) {
  // lines 9-12
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dut", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'dut' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'dut' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("Example"));
  ASSERT_NE(instance->getArguments(), nullptr);
  EXPECT_EQ(instance->getArguments()->size(), 2u);
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "select");
    ASSERT_NE(argument, nullptr) << ".select not connected";
    EXPECT_TRUE(argument->getConnByName()) << "select";
    EXPECT_NE(hldb::getActual<hldb::Variable>(argument->getHighConn()), nullptr) << ".select(select)";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()),
              hldb::findByName<hldb::Variable>("select", top->getVariables()))
        << ".select(select)";
  }
  {
    const hldb::NamedArgument *const argument = getArgument(instance, "data");
    ASSERT_NE(argument, nullptr) << ".data not connected";
    EXPECT_TRUE(argument->getConnByName()) << "data";
    EXPECT_NE(hldb::getActual<hldb::Net>(argument->getHighConn()), nullptr) << ".data(data)";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), hldb::findByName<hldb::Net>("data", top->getNets()))
        << ".data(data)";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
