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

// An instance of an undefined module, connected by position (IEEE 1800-2023 Sec 23.3.2):
//
//   module top;
//     wire [0:54] data; reg clock;
//     foo f(clock, data);                 // line 4
//     initial begin : foo ... end         // line 11, a block named like the module
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for foo at line 4.
// A block name and a module name live in different name spaces (Sec 3.13), so the block foo is legal.
//
// Source: tests/Zachjs/basic/multipack_port_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class MultipackPortTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "multipack_port_tb_v.hlc"}); }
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

TEST_F(MultipackPortTbVTest, ReportsUnsupportedTypespec) {
  // line 4: foo f(clock, data);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("foo"), 4, 5), nullptr) << "foo at line 4";
}

TEST_F(MultipackPortTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "data", 55);
  expectVariable(top, "clock", 1);
}

TEST_F(MultipackPortTbVTest, InstanceF) {
  // line 4: foo f(clock, data);
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("f", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'f' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'f' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("foo"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 2u);
  // Connection by position 0: clock.
  EXPECT_FALSE(instance->getArguments()->at(0)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Variable>(instance->getArguments()->at(0)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(instance->getArguments()->at(0)->getHighConn()),
            hldb::findByName<hldb::Variable>("clock", top->getVariables()));
  // Connection by position 1: data.
  EXPECT_FALSE(instance->getArguments()->at(1)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Net>(instance->getArguments()->at(1)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(1)->getHighConn()),
            hldb::findByName<hldb::Net>("data", top->getNets()));
}

TEST_F(MultipackPortTbVTest, NamedBlockFoo) {
  // line 11: initial begin : foo
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 2u);
  const hldb::Begin *found = nullptr;
  for (const hldb::Process *const process : *top->getProcesses()) {
    const hldb::Begin *const block = any_cast<hldb::Begin>(process->getStmt());
    if ((block != nullptr) && (block->getName() == "foo")) found = block;
  }
  EXPECT_NE(found, nullptr) << "no initial with a block named foo";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
