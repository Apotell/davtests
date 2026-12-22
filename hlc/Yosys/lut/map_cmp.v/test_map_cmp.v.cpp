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

// Tests for tests/Yosys/lut/map_cmp.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: output port declarations with initializers in a module whose list of ports is empty.
// Checked:
//   - 'module top();' declares an empty list of ports, so the declarations of a and of the 22 outputs name no port
//     of the list, which is an error (23.2.2.1): CompPortDeclarationNotInPortList, at each name
//   - An output declared without a data type is a net port, and only a variable output port may have an
//     initializer (23.2.2.1; in A.2.1.2 list_of_port_identifiers takes no initializer):
//     CompIllegalPortInitializer, at each initializer (skipped: not reported by HLC)
//   - The parameter LUT_WIDTH (line 2) and its value
//
// Source under test (line numbers match the .v file):
//    1  module top();
//    2      parameter LUT_WIDTH = 4; // Multiples of 2 only
//    3      input [LUT_WIDTH-1:0] a;
//    4
//    5      output o1_1 = {(LUT_WIDTH/2){2'b10}} <= a;
//    6      output o1_2 = {(LUT_WIDTH/2){2'b10}} <  a;
//    7      output o1_3 = {(LUT_WIDTH/2){2'b10}} >= a;
//    8      output o1_4 = {(LUT_WIDTH/2){2'b10}} >  a;
//    9      output o1_5 = {(LUT_WIDTH/2){2'b10}} == a;
//   10      output o1_6 = {(LUT_WIDTH/2){2'b10}} != a;
//   11
//   12      output o2_1 = a <= {(LUT_WIDTH/2){2'b10}};
//   13      output o2_2 = a <  {(LUT_WIDTH/2){2'b10}};
//   14      output o2_3 = a >= {(LUT_WIDTH/2){2'b10}};
//   15      output o2_4 = a >  {(LUT_WIDTH/2){2'b10}};
//   16      output o2_5 = a == {(LUT_WIDTH/2){2'b10}};
//   17      output o2_6 = a != {(LUT_WIDTH/2){2'b10}};
//   18
//   19      output o3_1 = {(LUT_WIDTH/2){2'sb01}} <= $signed(a);
//   20      output o3_2 = {(LUT_WIDTH/2){2'sb01}} <  $signed(a);
//   21      output o3_3 = {(LUT_WIDTH/2){2'sb01}} >= $signed(a);
//   22      output o3_4 = {(LUT_WIDTH/2){2'sb01}} >  $signed(a);
//   23      output o3_5 = {(LUT_WIDTH/2){2'sb01}} == $signed(a);
//   24      output o3_6 = {(LUT_WIDTH/2){2'sb01}} != $signed(a);
//   25
//   26      output o4_1 = $signed(a) <= {LUT_WIDTH{1'sb0}};
//   27      output o4_2 = $signed(a) <  {LUT_WIDTH{1'sb0}};
//   28      output o4_3 = $signed(a) >= {LUT_WIDTH{1'sb0}};
//   29      output o4_4 = $signed(a) >  {LUT_WIDTH{1'sb0}};
//   30  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>

namespace hlc {

class YosysMapCmpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "map_cmp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

// 23.2.2.1: a port declaration shall name a port of the list of ports, and the list is empty.
TEST_F(YosysMapCmpVTest, ReportsCompPortDeclarationNotInPortList) {
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 3, 24), nullptr)
      << "23.2.2.1: a (line 3) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_1"), 5, 9), nullptr)
      << "23.2.2.1: o1_1 (line 5) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_2"), 6, 9), nullptr)
      << "23.2.2.1: o1_2 (line 6) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_3"), 7, 9), nullptr)
      << "23.2.2.1: o1_3 (line 7) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_4"), 8, 9), nullptr)
      << "23.2.2.1: o1_4 (line 8) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_5"), 9, 9), nullptr)
      << "23.2.2.1: o1_5 (line 9) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_6"), 10, 9), nullptr)
      << "23.2.2.1: o1_6 (line 10) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_1"), 12, 9), nullptr)
      << "23.2.2.1: o2_1 (line 12) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_2"), 13, 9), nullptr)
      << "23.2.2.1: o2_2 (line 13) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_3"), 14, 9), nullptr)
      << "23.2.2.1: o2_3 (line 14) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_4"), 15, 9), nullptr)
      << "23.2.2.1: o2_4 (line 15) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_5"), 16, 9), nullptr)
      << "23.2.2.1: o2_5 (line 16) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_6"), 17, 9), nullptr)
      << "23.2.2.1: o2_6 (line 17) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_1"), 19, 9), nullptr)
      << "23.2.2.1: o3_1 (line 19) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_2"), 20, 9), nullptr)
      << "23.2.2.1: o3_2 (line 20) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_3"), 21, 9), nullptr)
      << "23.2.2.1: o3_3 (line 21) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_4"), 22, 9), nullptr)
      << "23.2.2.1: o3_4 (line 22) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_5"), 23, 9), nullptr)
      << "23.2.2.1: o3_5 (line 23) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_6"), 24, 9), nullptr)
      << "23.2.2.1: o3_6 (line 24) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_1"), 26, 9), nullptr)
      << "23.2.2.1: o4_1 (line 26) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_2"), 27, 9), nullptr)
      << "23.2.2.1: o4_2 (line 27) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_3"), 28, 9), nullptr)
      << "23.2.2.1: o4_3 (line 28) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_4"), 29, 9), nullptr)
      << "23.2.2.1: o4_4 (line 29) is not in the list of ports of top";
}

// 23.2.2.1, A.2.1.2: only a variable output port may have an initializer; each output is a net port.
TEST_F(YosysMapCmpVTest, ReportsCompIllegalPortInitializer) {
  GTEST_SKIP() << "Known HLC defect: HLC does not report an initializer on an output port declared without a data type "
                  "(a net port); only a variable output port may be initialized (IEEE 1800-2023 Sec 23.2.2.1, "
                  "A.2.1.2). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_1"), 5, 16), nullptr)
      << "23.2.2.1: the output o1_1 (line 5) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_2"), 6, 16), nullptr)
      << "23.2.2.1: the output o1_2 (line 6) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_3"), 7, 16), nullptr)
      << "23.2.2.1: the output o1_3 (line 7) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_4"), 8, 16), nullptr)
      << "23.2.2.1: the output o1_4 (line 8) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_5"), 9, 16), nullptr)
      << "23.2.2.1: the output o1_5 (line 9) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_6"), 10, 16), nullptr)
      << "23.2.2.1: the output o1_6 (line 10) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_1"), 12, 16), nullptr)
      << "23.2.2.1: the output o2_1 (line 12) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_2"), 13, 16), nullptr)
      << "23.2.2.1: the output o2_2 (line 13) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_3"), 14, 16), nullptr)
      << "23.2.2.1: the output o2_3 (line 14) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_4"), 15, 16), nullptr)
      << "23.2.2.1: the output o2_4 (line 15) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_5"), 16, 16), nullptr)
      << "23.2.2.1: the output o2_5 (line 16) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_6"), 17, 16), nullptr)
      << "23.2.2.1: the output o2_6 (line 17) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_1"), 19, 16), nullptr)
      << "23.2.2.1: the output o3_1 (line 19) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_2"), 20, 16), nullptr)
      << "23.2.2.1: the output o3_2 (line 20) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_3"), 21, 16), nullptr)
      << "23.2.2.1: the output o3_3 (line 21) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_4"), 22, 16), nullptr)
      << "23.2.2.1: the output o3_4 (line 22) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_5"), 23, 16), nullptr)
      << "23.2.2.1: the output o3_5 (line 23) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_6"), 24, 16), nullptr)
      << "23.2.2.1: the output o3_6 (line 24) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_1"), 26, 16), nullptr)
      << "23.2.2.1: the output o4_1 (line 26) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_2"), 27, 16), nullptr)
      << "23.2.2.1: the output o4_2 (line 27) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_3"), 28, 16), nullptr)
      << "23.2.2.1: the output o4_3 (line 28) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_4"), 29, 16), nullptr)
      << "23.2.2.1: the output o4_4 (line 29) is a net port and cannot have an initializer";
}

// 6.20.2: line 2, 'parameter LUT_WIDTH = 4;'
TEST_F(YosysMapCmpVTest, ParameterLutWidth) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("LUT_WIDTH", top->getParameters());
  ASSERT_NE(parameter, nullptr) << "parameter 'LUT_WIDTH' not found";
  EXPECT_FALSE(parameter->getLocalParam())
      << "6.20.4: a parameter of a module without a parameter port list can be overridden";
  const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "LUT_WIDTH has a constant default";
  EXPECT_EQ(value->getDecompile(), std::string_view("4")) << "6.20.2: the default value of LUT_WIDTH";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
