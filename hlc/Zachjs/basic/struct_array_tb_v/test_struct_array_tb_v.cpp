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
//     reg [56-1:0] in; reg [2:0] select; wire a; wire [3:0] b; wire [1:0] c;
//     Unpacker unpacker(in, select, a, b, c);     // line 9
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for Unpacker at line 9.
//
// Source: tests/Zachjs/basic/struct_array_tb.v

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

class StructArrayTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "struct_array_tb_v.hlc"}); }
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

TEST_F(StructArrayTbVTest, ReportsUnsupportedTypespec) {
  // line 9: Unpacker unpacker(in, select, a, b, c);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Unpacker"), 9, 5), nullptr)
      << "Unpacker at line 9";
}

TEST_F(StructArrayTbVTest, DeclarationsOfTop) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  expectWire(top, "a", 1);
  expectWire(top, "b", 4);
  expectWire(top, "c", 2);
  expectVariable(top, "in", 56);
  expectVariable(top, "select", 3);
}

TEST_F(StructArrayTbVTest, InstanceUnpacker) {
  // line 9: Unpacker unpacker(in, select, a, b, c);
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("unpacker", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'unpacker' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'unpacker' does not resolve";
  EXPECT_EQ(type->getName(), std::string_view("Unpacker"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 5u);
  // Connection by position 0: in.
  EXPECT_FALSE(instance->getArguments()->at(0)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Variable>(instance->getArguments()->at(0)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(instance->getArguments()->at(0)->getHighConn()),
            hldb::findByName<hldb::Variable>("in", top->getVariables()));
  // Connection by position 1: select.
  EXPECT_FALSE(instance->getArguments()->at(1)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Variable>(instance->getArguments()->at(1)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(instance->getArguments()->at(1)->getHighConn()),
            hldb::findByName<hldb::Variable>("select", top->getVariables()));
  // Connection by position 2: a.
  EXPECT_FALSE(instance->getArguments()->at(2)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Net>(instance->getArguments()->at(2)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(2)->getHighConn()),
            hldb::findByName<hldb::Net>("a", top->getNets()));
  // Connection by position 3: b.
  EXPECT_FALSE(instance->getArguments()->at(3)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Net>(instance->getArguments()->at(3)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(3)->getHighConn()),
            hldb::findByName<hldb::Net>("b", top->getNets()));
  // Connection by position 4: c.
  EXPECT_FALSE(instance->getArguments()->at(4)->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Net>(instance->getArguments()->at(4)->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(instance->getArguments()->at(4)->getHighConn()),
            hldb::findByName<hldb::Net>("c", top->getNets()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
