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

// Instances of undefined cells (IEEE 1800-2023 Sec 23.3.2):
//
//   module f1_test(in1, in2, out); ...
//     BUF synth_BUF_0(.in(synth_net_1), .out(out));                                          // line 9
//     DIV1 synth_DIV(.in1(in1), .in2(in2), .rem(synth_net_0), .out(synth_net_1));            // line 11
//   module f2_test(clk, cond, data); ...
//     AND2 synth_AND(.in({synth_net_0, synth_net_1}), .out(synth_net_2));                    // line 38
//     ... AND2, BUF, MUX2, FF and VCC instances, lines 40-63
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for each of the 17 instances.
//
// Source: tests/Yosys/hana/test_simulation_vlib.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysTestSimulationVlibVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "test_simulation_vlib.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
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

TEST_F(YosysTestSimulationVlibVTest, ReportsUnsupportedTypespec) {
  // One for each instance of an undefined cell.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 9, 1), nullptr) << "BUF at line 9";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("DIV1"), 11, 1), nullptr) << "DIV1 at line 11";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 38, 1), nullptr) << "AND2 at line 38";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 40, 1), nullptr) << "AND2 at line 40";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 42, 1), nullptr) << "AND2 at line 42";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 44, 1), nullptr) << "AND2 at line 44";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 46, 1), nullptr) << "BUF at line 46";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 47, 1), nullptr) << "BUF at line 47";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 49, 1), nullptr) << "BUF at line 49";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 51, 1), nullptr) << "BUF at line 51";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MUX2"), 52, 1), nullptr) << "MUX2 at line 52";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MUX2"), 54, 1), nullptr) << "MUX2 at line 54";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FF"), 57, 1), nullptr) << "FF at line 57";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 58, 1), nullptr) << "VCC at line 58";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 60, 1), nullptr) << "VCC at line 60";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 61, 1), nullptr) << "VCC at line 61";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 63, 1), nullptr) << "VCC at line 63";
}

TEST_F(YosysTestSimulationVlibVTest, InstanceSynthDiv) {
  // line 11: DIV1 synth_DIV(.in1(in1), .in2(in2), .rem(synth_net_0), .out(synth_net_1));
  const hldb::Module *const module = getModule("f1_test");
  ASSERT_NE(module, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("synth_DIV", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'synth_DIV' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getName(), std::string_view("DIV1"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u);
  for (const std::pair<std::string_view, std::string_view> &expected :
       {std::pair<std::string_view, std::string_view>{"in1", "in1"},
        {"in2", "in2"},
        {"rem", "synth_net_0"},
        {"out", "synth_net_1"}}) {
    const hldb::NamedArgument *const argument = getArgument(instance, expected.first);
    ASSERT_NE(argument, nullptr) << "." << expected.first << " not connected";
    const hldb::Net *const net = hldb::findByName<hldb::Net>(expected.second, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << expected.second << "' not found";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), net) << "." << expected.first;
  }
}

TEST_F(YosysTestSimulationVlibVTest, ConcatenationConnection) {
  // line 38: AND2 synth_AND(.in({synth_net_0, synth_net_1}), .out(synth_net_2));
  const hldb::Module *const module = getModule("f2_test");
  ASSERT_NE(module, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("synth_AND", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'synth_AND' not found";
  const hldb::NamedArgument *const argument = getArgument(instance, "in");
  ASSERT_NE(argument, nullptr) << ".in not connected";
  const hldb::Operation *const concat = argument->getHighConn<hldb::Operation>();
  ASSERT_NE(concat, nullptr) << ".in is not connected to an operation";
  EXPECT_EQ(concat->getOpType(), vpiConcatOp);
  ASSERT_NE(concat->getOperands(), nullptr);
  ASSERT_EQ(concat->getOperands()->size(), 2u);
  const hldb::Net *const net0 = hldb::findByName<hldb::Net>("synth_net_0", module->getNets());
  ASSERT_NE(net0, nullptr);
  const hldb::Net *const net1 = hldb::findByName<hldb::Net>("synth_net_1", module->getNets());
  ASSERT_NE(net1, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(concat->getOperands()->at(0)), net0);
  EXPECT_EQ(hldb::getActual<hldb::Net>(concat->getOperands()->at(1)), net1);
}

TEST_F(YosysTestSimulationVlibVTest, AllInstancesOfF2) {
  // lines 38-63
  const hldb::Module *const module = getModule("f2_test");
  ASSERT_NE(module, nullptr);
  const struct {
    std::string_view m_name;
    std::string_view m_cell;
  } expected[] = {{"synth_AND", "AND2"},  {"synth_AND_0", "AND2"}, {"synth_AND_1", "AND2"}, {"synth_AND_2", "AND2"},
                  {"synth_BUF", "BUF"},   {"synth_BUF_0", "BUF"},  {"synth_BUF_1", "BUF"},  {"synth_BUF_2", "BUF"},
                  {"synth_MUX", "MUX2"},  {"synth_MUX_0", "MUX2"}, {"synth_FF", "FF"},      {"synth_VCC", "VCC"},
                  {"synth_VCC_0", "VCC"}, {"synth_VCC_1", "VCC"},  {"synth_VCC_2", "VCC"}};
  for (const auto &e : expected) {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>(e.m_name, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_name << "' not found";
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << e.m_name;
    EXPECT_EQ(type->getName(), e.m_cell) << e.m_name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
