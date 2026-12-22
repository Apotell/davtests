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

// Tests for tests/YosysTestSuite/hana/test_simulation_vlib.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: instances of cells that are not defined in this compilation, connected by name.
// Checked:
//   - Each of the 17 instances names a module that is defined nowhere in the compilation, which is an error
//     (23.3.2): UnsupportedTypespec, at the cell name
//   - synth_DIV (line 11): its type names DIV1, and its four named connections bind to the nets of f1_test
//   - synth_AND (line 38): '.in({synth_net_0, synth_net_1})' connects a concatenation of two nets (11.4.12)
//   - f2_test (lines 38-63): each instance names its cell
// Not checked:
//   - The ports of the cells, which are defined in a separate file of the test suite, not compiled here
//
// Source under test (line numbers match the .v file):
//    1  // test_simulation_mod_1_xx.v
//    2  module f1_test(in1, in2, out);
//    3  input in1;
//    4  input in2;
//    5  output out;
//    6
//    7  wire  synth_net_0;
//    8  wire  synth_net_1;
//    9  BUF synth_BUF_0(.in(synth_net_1), .out(out
//   10      ));
//   11  DIV1 synth_DIV(.in1(in1), .in2(in2), .rem(synth_net_0), .out(synth_net_1
//   12      ));
//   13  endmodule
//   14
//   15  // test_simulation_always_31_tt.v
//   16  module f2_test(clk, cond, data);
//   17  input cond;
//   18  input clk;
//   19  output data;
//   20
//   21  wire  synth_net;
//   22  wire  synth_net_0;
//   23  wire  synth_net_1;
//   24  wire  synth_net_2;
//   25
//   26  wire  synth_net_3;
//   27  wire  synth_net_4;
//   28  wire  synth_net_5;
//   29  wire  synth_net_6;
//   30
//   31  wire  synth_net_7;
//   32  wire  synth_net_8;
//   33  wire  synth_net_9;
//   34  wire  synth_net_10;
//   35
//   36  wire  synth_net_11;
//   37  wire  tmp;
//   38  AND2 synth_AND(.in({synth_net_0, synth_net_1}), .
//   39      out(synth_net_2));
//   40  AND2 synth_AND_0(.in({synth_net_3, synth_net_4}), .out(
//   41      synth_net_5));
//   42  AND2 synth_AND_1(.in({synth_net_6, synth_net_7}), .out(
//   43      synth_net_8));
//   44  AND2 synth_AND_2(.in({synth_net_9, synth_net_10}), .out(
//   45      synth_net_11));
//   46  BUF synth_BUF(.in(synth_net), .out(synth_net_0));
//   47  BUF
//   48      synth_BUF_0(.in(data), .out(synth_net_3));
//   49  BUF synth_BUF_1(.in(synth_net_8)
//   50      , .out(tmp));
//   51  BUF synth_BUF_2(.in(tmp), .out(synth_net_9));
//   52  MUX2 synth_MUX(.
//   53      in({synth_net_2, synth_net_5}), .select(cond), .out(synth_net_6));
//   54  MUX2
//   55      synth_MUX_0(.in({synth_net_1, synth_net_4}), .select(cond), .out(synth_net_7
//   56      ));
//   57  FF synth_FF(.d(synth_net_11), .clk(clk), .q(data));
//   58  VCC synth_VCC(.out(
//   59      synth_net));
//   60  VCC synth_VCC_0(.out(synth_net_1));
//   61  VCC synth_VCC_1(.out(
//   62      synth_net_4));
//   63  VCC synth_VCC_2(.out(synth_net_10));
//   64  endmodule
//   65

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteTestSimulationVlibVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "test_simulation_vlib.hlc"}); }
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

// 23.3.2: an instance names a module that is defined; none of the cells is defined in this compilation.
TEST_F(YosysTestSuiteTestSimulationVlibVTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 9, 1), nullptr)
      << "23.3.2: the cell BUF instantiated at line 9 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("DIV1"), 11, 1), nullptr)
      << "23.3.2: the cell DIV1 instantiated at line 11 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 38, 1), nullptr)
      << "23.3.2: the cell AND2 instantiated at line 38 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 40, 1), nullptr)
      << "23.3.2: the cell AND2 instantiated at line 40 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 42, 1), nullptr)
      << "23.3.2: the cell AND2 instantiated at line 42 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 44, 1), nullptr)
      << "23.3.2: the cell AND2 instantiated at line 44 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 46, 1), nullptr)
      << "23.3.2: the cell BUF instantiated at line 46 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 47, 1), nullptr)
      << "23.3.2: the cell BUF instantiated at line 47 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 49, 1), nullptr)
      << "23.3.2: the cell BUF instantiated at line 49 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 51, 1), nullptr)
      << "23.3.2: the cell BUF instantiated at line 51 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MUX2"), 52, 1), nullptr)
      << "23.3.2: the cell MUX2 instantiated at line 52 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MUX2"), 54, 1), nullptr)
      << "23.3.2: the cell MUX2 instantiated at line 54 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FF"), 57, 1), nullptr)
      << "23.3.2: the cell FF instantiated at line 57 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 58, 1), nullptr)
      << "23.3.2: the cell VCC instantiated at line 58 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 60, 1), nullptr)
      << "23.3.2: the cell VCC instantiated at line 60 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 61, 1), nullptr)
      << "23.3.2: the cell VCC instantiated at line 61 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 63, 1), nullptr)
      << "23.3.2: the cell VCC instantiated at line 63 is not defined";
}

// 23.3.2.2: line 11, 'DIV1 synth_DIV(.in1(in1), .in2(in2), .rem(synth_net_0), .out(synth_net_1));'
TEST_F(YosysTestSuiteTestSimulationVlibVTest, InstanceSynthDiv) {
  const hldb::Module *const module = getModule("f1_test");
  ASSERT_NE(module, nullptr) << "module 'f1_test' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("synth_DIV", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'synth_DIV' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of synth_DIV is not resolved, since DIV1 is not defined";
  EXPECT_EQ(type->getName(), std::string_view("DIV1")) << "23.3.2: synth_DIV is an instance of DIV1";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.2: four connections by name";
  for (const std::pair<std::string_view, std::string_view> &expected :
       {std::pair<std::string_view, std::string_view>{"in1", "in1"},
        {"in2", "in2"},
        {"rem", "synth_net_0"},
        {"out", "synth_net_1"}}) {
    const hldb::NamedArgument *const argument = getArgument(instance, expected.first);
    ASSERT_NE(argument, nullptr) << "." << expected.first << " not connected";
    const hldb::Net *const net = hldb::findByName<hldb::Net>(expected.second, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << expected.second << "' not found";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), net)
        << "23.3.2.2: ." << expected.first << " connects the net " << expected.second;
  }
}

// 11.4.12: line 38, 'AND2 synth_AND(.in({synth_net_0, synth_net_1}), .out(synth_net_2));'
TEST_F(YosysTestSuiteTestSimulationVlibVTest, ConcatenationConnection) {
  const hldb::Module *const module = getModule("f2_test");
  ASSERT_NE(module, nullptr) << "module 'f2_test' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("synth_AND", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'synth_AND' not found";
  const hldb::NamedArgument *const argument = getArgument(instance, "in");
  ASSERT_NE(argument, nullptr) << ".in not connected";
  const hldb::Operation *const concat = argument->getHighConn<hldb::Operation>();
  ASSERT_NE(concat, nullptr) << ".in is not connected to an operation";
  EXPECT_EQ(concat->getOpType(), vpiConcatOp) << "11.4.12: .in connects a concatenation";
  ASSERT_NE(concat->getOperands(), nullptr);
  ASSERT_EQ(concat->getOperands()->size(), 2u) << "11.4.12: {synth_net_0, synth_net_1} has two operands";
  const hldb::Net *const net0 = hldb::findByName<hldb::Net>("synth_net_0", module->getNets());
  ASSERT_NE(net0, nullptr);
  const hldb::Net *const net1 = hldb::findByName<hldb::Net>("synth_net_1", module->getNets());
  ASSERT_NE(net1, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(concat->getOperands()->at(0)), net0) << "operand 0 is synth_net_0";
  EXPECT_EQ(hldb::getActual<hldb::Net>(concat->getOperands()->at(1)), net1) << "operand 1 is synth_net_1";
}

// 23.3.2: lines 38-63, each instance of f2_test names its cell.
TEST_F(YosysTestSuiteTestSimulationVlibVTest, AllInstancesOfF2) {
  const hldb::Module *const module = getModule("f2_test");
  ASSERT_NE(module, nullptr) << "module 'f2_test' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_cell;
  };
  const Expected expected[] = {{"synth_AND", "AND2"},   {"synth_AND_0", "AND2"}, {"synth_AND_1", "AND2"},
                               {"synth_AND_2", "AND2"}, {"synth_BUF", "BUF"},    {"synth_BUF_0", "BUF"},
                               {"synth_BUF_1", "BUF"},  {"synth_BUF_2", "BUF"},  {"synth_MUX", "MUX2"},
                               {"synth_MUX_0", "MUX2"}, {"synth_FF", "FF"},      {"synth_VCC", "VCC"},
                               {"synth_VCC_0", "VCC"},  {"synth_VCC_1", "VCC"},  {"synth_VCC_2", "VCC"}};
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>(e.m_name, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_name << "' not found";
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << e.m_name;
    EXPECT_EQ(type->getName(), e.m_cell) << "23.3.2: " << e.m_name << " is an instance of " << e.m_cell;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
