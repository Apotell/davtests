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

// Tests for tests/YosysTestSuite/opt/opt_rmdff.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: instances of cells named by escaped identifiers, which are not defined in this compilation.
// Checked:
//   - Each of the 29 instances names a module that is defined nowhere in the compilation, which is an error
//     (23.3.2): UnsupportedTypespec, at the cell name
//   - The name of an escaped identifier leaves out the backslash and the terminating white space (5.6.1), so the
//     instances name the cells $dffe, $_DFFE_PP_ and $_DFFE_NN_
//   - remove0 (line 2): its three ordered-as-written named parameter overrides (23.10.2.2)
//   - (* init = ... *) wire Q1, Q4, Q29: the attribute belongs to the net declaration it precedes (5.12)
// Not checked:
//   - The ports and parameters of the cells: they belong to the internal cell library of a synthesis tool,
//     which this test does not compile
//
// Source under test (line numbers match the .v file):
//    1  module opt_rmdff_test (input C, input D, input E, output [29:0] Q);
//    2  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove0 (.CLK(C), .D(D), .EN(1'b0), .Q(Q[0])); // E ...
//    3  (* init = "1'b1" *) wire Q1; assign Q[1] = Q1;
//    4  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove1 (.CLK(C), .D(D), .EN(1'b0), .Q(Q1)); // EN  ...
//    5  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove2 (.CLK(C), .D(D), .EN(1'bx), .Q(Q[2])); // E ...
//    6  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) keep3 (.CLK(C), .D(D), .EN(1'b1), .Q(Q[3])); // EN  ...
//    7  (* init = "1'b0" *) wire Q4; assign Q[4] = Q4;
//    8  \$dffe #(.WIDTH(1), .CLK_POLARITY(0), .EN_POLARITY(1)) keep4 (.CLK(C), .D(D), .EN(1'b1), .Q(Q4)); // EN is ...
//    9  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove5 (.CLK(C), .D(D), .EN(1'b1), .Q(Q[5])); // E ...
//   10  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove6 (.CLK(C), .D(D), .EN(1'bx), .Q(Q[6])); // E ...
//   11  (* init = "1'b0" *) wire Q7; assign Q[7] = Q7;
//   12  \$dffe #(.WIDTH(1), .CLK_POLARITY(0), .EN_POLARITY(0)) keep7 (.CLK(C), .D(D), .EN(E), .Q(Q7)); // EN is no ...
//   13
//   14  \$_DFFE_PP_ remove8 (.C(C), .D(D), .E(1'b0), .Q(Q[8])); // EN is never active
//   15  (* init = "1'b1" *) wire Q9; assign Q[9] = Q9;
//   16  \$_DFFE_PP_ remove9 (.C(C), .D(D), .E(1'b0), .Q(Q9)); // EN is never active
//   17  \$_DFFE_PP_ remove10 (.C(C), .D(D), .E(1'bx), .Q(Q[10])); // EN is don't care
//   18  \$_DFFE_PP_ keep11 (.C(C), .D(D), .E(1'b1), .Q(Q[11])); // EN is always active
//   19  (* init = "1'b0" *) wire Q12; assign Q[12] = Q12;
//   20  \$_DFFE_PP_ keep12 (.C(C), .D(D), .E(1'b1), .Q(Q12)); // EN is always active
//   21
//   22  \$_DFFE_NN_ remove13 (.C(C), .D(D), .E(1'b1), .Q(Q[13])); // EN is never active
//   23  (* init = "1'b1" *) wire Q14; assign Q[14] = Q14;
//   24  \$_DFFE_NN_ remove14 (.C(C), .D(D), .E(1'b1), .Q(Q14)); // EN is never active
//   25  \$_DFFE_NN_ remove15 (.C(C), .D(D), .E(1'bx), .Q(Q[15])); // EN is don't care
//   26  \$_DFFE_NN_ keep16 (.C(C), .D(D), .E(1'b0), .Q(Q[16])); // EN is always active
//   27  (* init = "1'b0" *) wire Q17; assign Q[17] = Q17;
//   28  \$_DFFE_NN_ keep17 (.C(C), .D(D), .E(1'b0), .Q(Q17)); // EN is always active
//   29
//   30  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove18 (.CLK(1'b0), .D(D), .EN(E), .Q(Q[18])); // ...
//   31  (* init = "1'b1" *) wire Q19; assign Q[19] = Q19;
//   32  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove19 (.CLK(1'b1), .D(D), .EN(E), .Q(Q19)); // C ...
//   33  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove20 (.CLK(C), .D(1'bx), .EN(E), .Q(Q[20])); // ...
//   34  (* init = "1'b0" *) wire Q21; assign Q[21] = Q21;
//   35  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) keep21 (.CLK(C), .D(1'bx), .EN(E), .Q(Q21)); // D i ...
//   36  //\$dffe #(.WIDTH(1), .CLK_POLARITY(0), .EN_POLARITY(1)) remove22 (.CLK(C), .D(1'b0), .EN(1'b1), .Q(Q[22]) ...
//   37  //                                                                                                         ...
//   38  (* init = "1'b0" *) wire Q23; assign Q[23] = Q23;
//   39  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) noenable23 (.CLK(C), .D(1'b0), .EN(1'b1), .Q(Q23)); ...
//   40  (* init = "1'b1" *) wire Q24; assign Q[24] = Q24;
//   41  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) keep24 (.CLK(C), .D(1'b0), .EN(1'b0), .Q(Q24)); //  ...
//   42  (* init = "1'b1" *) wire Q25; assign Q[25] = Q25;
//   43  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove25 (.CLK(C), .D(1'b0), .EN(1'b1), .Q(Q25)); / ...
//   44  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove26 (.CLK(C), .D(Q[26]), .EN(1'b1), .Q(Q[26])) ...
//   45  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove27 (.CLK(C), .D(Q[27]), .EN(1'b1), .Q(Q[27])) ...
//   46  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(0)) remove28 (.CLK(C), .D(Q[28]), .EN(E), .Q(Q[28])); / ...
//   47  (* init = "1'b1" *) wire Q29; assign Q[29] = Q29;
//   48  \$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) keep29 (.CLK(C), .D(Q[29]), .EN(1'b1), .Q(Q29)); // ...
//   49
//   50  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/param_assign.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteOptRmdffVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "opt_rmdff.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("opt_rmdff_test", m_design->getAllModules());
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
TEST_F(YosysTestSuiteOptRmdffVTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 2, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 2 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 4, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 4 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 5, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 5 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 6, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 6 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 8, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 8 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 9, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 9 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 10, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 10 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 12, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 12 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 14, 1), nullptr)
      << "23.3.2: the cell $_DFFE_PP_ instantiated at line 14 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 16, 1), nullptr)
      << "23.3.2: the cell $_DFFE_PP_ instantiated at line 16 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 17, 1), nullptr)
      << "23.3.2: the cell $_DFFE_PP_ instantiated at line 17 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 18, 1), nullptr)
      << "23.3.2: the cell $_DFFE_PP_ instantiated at line 18 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_PP_"), 20, 1), nullptr)
      << "23.3.2: the cell $_DFFE_PP_ instantiated at line 20 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 22, 1), nullptr)
      << "23.3.2: the cell $_DFFE_NN_ instantiated at line 22 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 24, 1), nullptr)
      << "23.3.2: the cell $_DFFE_NN_ instantiated at line 24 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 25, 1), nullptr)
      << "23.3.2: the cell $_DFFE_NN_ instantiated at line 25 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 26, 1), nullptr)
      << "23.3.2: the cell $_DFFE_NN_ instantiated at line 26 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$_DFFE_NN_"), 28, 1), nullptr)
      << "23.3.2: the cell $_DFFE_NN_ instantiated at line 28 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 30, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 30 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 32, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 32 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 33, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 33 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 35, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 35 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 39, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 39 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 41, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 41 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 43, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 43 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 44, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 44 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 45, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 45 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 46, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 46 is not defined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("$dffe"), 48, 1), nullptr)
      << "23.3.2: the cell $dffe instantiated at line 48 is not defined";
}

// 23.3.2, 5.6.1: each instance names its cell, without the backslash of the escaped identifier.
TEST_F(YosysTestSuiteOptRmdffVTest, InstancesNameTheirCells) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'opt_rmdff_test' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_cell;
  };
  const Expected expected[] = {
      {"remove0", "$dffe"},      {"remove1", "$dffe"},       {"remove2", "$dffe"},       {"keep3", "$dffe"},
      {"keep4", "$dffe"},        {"remove5", "$dffe"},       {"remove6", "$dffe"},       {"keep7", "$dffe"},
      {"remove8", "$_DFFE_PP_"}, {"remove9", "$_DFFE_PP_"},  {"remove10", "$_DFFE_PP_"}, {"keep11", "$_DFFE_PP_"},
      {"keep12", "$_DFFE_PP_"},  {"remove13", "$_DFFE_NN_"}, {"remove14", "$_DFFE_NN_"}, {"remove15", "$_DFFE_NN_"},
      {"keep16", "$_DFFE_NN_"},  {"keep17", "$_DFFE_NN_"},   {"remove18", "$dffe"},      {"remove19", "$dffe"},
      {"remove20", "$dffe"},     {"keep21", "$dffe"},        {"noenable23", "$dffe"},    {"keep24", "$dffe"},
      {"remove25", "$dffe"},     {"remove26", "$dffe"},      {"remove27", "$dffe"},      {"remove28", "$dffe"},
      {"keep29", "$dffe"}};
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>(e.m_name, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_name << "' not found";
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << e.m_name;
    EXPECT_EQ(type->getName(), e.m_cell) << "23.3.2, 5.6.1: " << e.m_name << " is an instance of " << e.m_cell;
  }
}

// 23.10.2.2: line 2, '\$dffe #(.WIDTH(1), .CLK_POLARITY(1), .EN_POLARITY(1)) remove0 (...);'
TEST_F(YosysTestSuiteOptRmdffVTest, ParameterOverridesOfRemove0) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'opt_rmdff_test' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("remove0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'remove0' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of remove0 is not resolved, since $dffe is not defined";
  ASSERT_NE(type->getParamAssigns(), nullptr);
  ASSERT_EQ(type->getParamAssigns()->size(), 3u) << "23.10.2.2: three overrides by name";
  const std::string_view names[] = {"WIDTH", "CLK_POLARITY", "EN_POLARITY"};
  for (size_t i = 0; i < 3; ++i) {
    // Ordered as written.
    const hldb::ParamAssign *const assign = type->getParamAssigns()->at(i);
    EXPECT_TRUE(assign->getConnByName()) << "23.10.2.2: " << names[i] << " is overridden by name";
    const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr) << names[i];
    EXPECT_EQ(lhs->getName(), names[i]) << "23.10.2.2: override " << i << " names " << names[i];
    const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
    ASSERT_NE(rhs, nullptr) << names[i];
    EXPECT_EQ(rhs->getDecompile(), std::string_view("1")) << "the value given to " << names[i];
  }
}

// 5.12: line 3, '(* init = "1'b1" *) wire Q1;' -- the attribute belongs to the declaration it precedes.
TEST_F(YosysTestSuiteOptRmdffVTest, InitAttributesOnWires) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'opt_rmdff_test' not found";
  for (const std::pair<std::string_view, std::string_view> &expected :
       {std::pair<std::string_view, std::string_view>{"Q1", "\"1'b1\""}, {"Q4", "\"1'b0\""}, {"Q29", "\"1'b1\""}}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(expected.first, module->getNets());
    ASSERT_NE(net, nullptr) << "net '" << expected.first << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7: " << expected.first << " is declared wire";
    const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("init", net->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute init belongs to the declaration of " << expected.first;
    const hldb::Constant *const value = attribute->getValue<hldb::Constant>();
    ASSERT_NE(value, nullptr) << expected.first;
    EXPECT_EQ(value->getDecompile(), expected.second) << "5.12: the value of the attribute init of " << expected.first;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
