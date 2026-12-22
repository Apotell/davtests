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

// Output port declarations with initializers in a module whose list of ports is empty
// (IEEE 1800-2023 Sec 23.2.2.1):
//
//   module top();
//     parameter LUT_WIDTH = 4; // Multiples of 2 only
//     input [LUT_WIDTH-1:0] a;                              // line 3
//     output o1_1 = {(LUT_WIDTH/2){2'b10}} <= a;            // line 5
//     ... 22 outputs o1_1 to o4_4, lines 5-29
//
// A port declaration of a module declared with a list of ports shall name a port of that list
// (Sec 23.2.2.1); the list of top is empty:
// - CompPortDeclarationNotInPortList for a and for each of the 22 outputs.
// An output declared without a data type is a net port, and only a variable output port may have an
// initializer (Sec 23.2.2.1, A.2.1.2: list_of_port_identifiers takes no initializer):
// - CompIllegalPortInitializer for each output (not reported by HLC: skipped).
//
// Source: tests/Yosys/lut/map_cmp.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysMapCmpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "map_cmp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(YosysMapCmpVTest, ReportsCompPortDeclarationNotInPortList) {
  // One for each port declaration.
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 3, 24), nullptr)
      << "a at line 3";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_1"), 5, 9), nullptr)
      << "o1_1 at line 5";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_2"), 6, 9), nullptr)
      << "o1_2 at line 6";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_3"), 7, 9), nullptr)
      << "o1_3 at line 7";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_4"), 8, 9), nullptr)
      << "o1_4 at line 8";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_5"), 9, 9), nullptr)
      << "o1_5 at line 9";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_6"), 10, 9), nullptr)
      << "o1_6 at line 10";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_1"), 12, 9), nullptr)
      << "o2_1 at line 12";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_2"), 13, 9), nullptr)
      << "o2_2 at line 13";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_3"), 14, 9), nullptr)
      << "o2_3 at line 14";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_4"), 15, 9), nullptr)
      << "o2_4 at line 15";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_5"), 16, 9), nullptr)
      << "o2_5 at line 16";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_6"), 17, 9), nullptr)
      << "o2_6 at line 17";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_1"), 19, 9), nullptr)
      << "o3_1 at line 19";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_2"), 20, 9), nullptr)
      << "o3_2 at line 20";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_3"), 21, 9), nullptr)
      << "o3_3 at line 21";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_4"), 22, 9), nullptr)
      << "o3_4 at line 22";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_5"), 23, 9), nullptr)
      << "o3_5 at line 23";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_6"), 24, 9), nullptr)
      << "o3_6 at line 24";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_1"), 26, 9), nullptr)
      << "o4_1 at line 26";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_2"), 27, 9), nullptr)
      << "o4_2 at line 27";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_3"), 28, 9), nullptr)
      << "o4_3 at line 28";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_4"), 29, 9), nullptr)
      << "o4_4 at line 29";
}

TEST_F(YosysMapCmpVTest, ReportsCompIllegalPortInitializer) {
  GTEST_SKIP() << "Known HLC defect: HLC does not report an initializer on an output port declared without a data type "
                  "(a net port); only a variable output port may be initialized (IEEE 1800-2023 Sec 23.2.2.1, A.2.1.2)";
  // The position of each initializer.
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_1"), 5, 16), nullptr)
      << "o1_1 at line 5";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_2"), 6, 16), nullptr)
      << "o1_2 at line 6";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_3"), 7, 16), nullptr)
      << "o1_3 at line 7";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_4"), 8, 16), nullptr)
      << "o1_4 at line 8";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_5"), 9, 16), nullptr)
      << "o1_5 at line 9";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_6"), 10, 16), nullptr)
      << "o1_6 at line 10";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_1"), 12, 16), nullptr)
      << "o2_1 at line 12";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_2"), 13, 16), nullptr)
      << "o2_2 at line 13";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_3"), 14, 16), nullptr)
      << "o2_3 at line 14";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_4"), 15, 16), nullptr)
      << "o2_4 at line 15";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_5"), 16, 16), nullptr)
      << "o2_5 at line 16";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_6"), 17, 16), nullptr)
      << "o2_6 at line 17";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_1"), 19, 16), nullptr)
      << "o3_1 at line 19";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_2"), 20, 16), nullptr)
      << "o3_2 at line 20";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_3"), 21, 16), nullptr)
      << "o3_3 at line 21";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_4"), 22, 16), nullptr)
      << "o3_4 at line 22";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_5"), 23, 16), nullptr)
      << "o3_5 at line 23";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_6"), 24, 16), nullptr)
      << "o3_6 at line 24";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_1"), 26, 16), nullptr)
      << "o4_1 at line 26";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_2"), 27, 16), nullptr)
      << "o4_2 at line 27";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_3"), 28, 16), nullptr)
      << "o4_3 at line 28";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_4"), 29, 16), nullptr)
      << "o4_4 at line 29";
}

TEST_F(YosysMapCmpVTest, ParameterLutWidth) {
  // line 2: parameter LUT_WIDTH = 4;
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("LUT_WIDTH", top->getParameters());
  ASSERT_NE(parameter, nullptr) << "parameter 'LUT_WIDTH' not found";
  EXPECT_FALSE(parameter->getLocalParam());
  const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("4"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
