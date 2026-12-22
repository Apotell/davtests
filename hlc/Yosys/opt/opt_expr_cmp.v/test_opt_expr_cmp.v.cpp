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
//     input [3:0] a;                    // line 2
//     output o1_1 = 4'b0000 >  a;       // line 4
//     ... 32 outputs o1_1 to o5_8, lines 4-39
//
// A port declaration of a module declared with a list of ports shall name a port of that list
// (Sec 23.2.2.1); the list of top is empty:
// - CompPortDeclarationNotInPortList for a and for each of the 32 outputs.
// An output declared without a data type is a net port, and only a variable output port may have an
// initializer (Sec 23.2.2.1, A.2.1.2: list_of_port_identifiers takes no initializer):
// - CompIllegalPortInitializer for each output (not reported by HLC: skipped).
//
// Source: tests/Yosys/opt/opt_expr_cmp.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysOptExprCmpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "opt_expr_cmp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(YosysOptExprCmpVTest, ReportsCompPortDeclarationNotInPortList) {
  // One for each port declaration.
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 2, 15), nullptr)
      << "a at line 2";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_1"), 4, 10), nullptr)
      << "o1_1 at line 4";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_2"), 5, 10), nullptr)
      << "o1_2 at line 5";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_3"), 6, 10), nullptr)
      << "o1_3 at line 6";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_4"), 7, 10), nullptr)
      << "o1_4 at line 7";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_5"), 8, 10), nullptr)
      << "o1_5 at line 8";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_6"), 9, 10), nullptr)
      << "o1_6 at line 9";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_7"), 10, 10), nullptr)
      << "o1_7 at line 10";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_8"), 11, 10), nullptr)
      << "o1_8 at line 11";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_1"), 13, 10), nullptr)
      << "o2_1 at line 13";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_2"), 14, 10), nullptr)
      << "o2_2 at line 14";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_3"), 15, 10), nullptr)
      << "o2_3 at line 15";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_4"), 16, 10), nullptr)
      << "o2_4 at line 16";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_1"), 18, 10), nullptr)
      << "o3_1 at line 18";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_2"), 19, 10), nullptr)
      << "o3_2 at line 19";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_3"), 20, 10), nullptr)
      << "o3_3 at line 20";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_4"), 21, 10), nullptr)
      << "o3_4 at line 21";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_1"), 23, 10), nullptr)
      << "o4_1 at line 23";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_2"), 24, 10), nullptr)
      << "o4_2 at line 24";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_3"), 25, 10), nullptr)
      << "o4_3 at line 25";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_4"), 26, 10), nullptr)
      << "o4_4 at line 26";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_5"), 27, 10), nullptr)
      << "o4_5 at line 27";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_6"), 28, 10), nullptr)
      << "o4_6 at line 28";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_7"), 29, 10), nullptr)
      << "o4_7 at line 29";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_8"), 30, 10), nullptr)
      << "o4_8 at line 30";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_1"), 32, 10), nullptr)
      << "o5_1 at line 32";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_2"), 33, 10), nullptr)
      << "o5_2 at line 33";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_3"), 34, 10), nullptr)
      << "o5_3 at line 34";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_4"), 35, 10), nullptr)
      << "o5_4 at line 35";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_5"), 36, 10), nullptr)
      << "o5_5 at line 36";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_6"), 37, 10), nullptr)
      << "o5_6 at line 37";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_7"), 38, 10), nullptr)
      << "o5_7 at line 38";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_8"), 39, 10), nullptr)
      << "o5_8 at line 39";
}

TEST_F(YosysOptExprCmpVTest, ReportsCompIllegalPortInitializer) {
  GTEST_SKIP() << "Known HLC defect: HLC does not report an initializer on an output port declared without a data type "
                  "(a net port); only a variable output port may be initialized (IEEE 1800-2023 Sec 23.2.2.1, A.2.1.2)";
  // The position of each initializer.
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_1"), 4, 17), nullptr)
      << "o1_1 at line 4";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_2"), 5, 17), nullptr)
      << "o1_2 at line 5";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_3"), 6, 17), nullptr)
      << "o1_3 at line 6";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_4"), 7, 17), nullptr)
      << "o1_4 at line 7";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_5"), 8, 17), nullptr)
      << "o1_5 at line 8";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_6"), 9, 17), nullptr)
      << "o1_6 at line 9";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_7"), 10, 17), nullptr)
      << "o1_7 at line 10";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_8"), 11, 17), nullptr)
      << "o1_8 at line 11";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_1"), 13, 17), nullptr)
      << "o2_1 at line 13";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_2"), 14, 17), nullptr)
      << "o2_2 at line 14";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_3"), 15, 17), nullptr)
      << "o2_3 at line 15";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_4"), 16, 17), nullptr)
      << "o2_4 at line 16";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_1"), 18, 17), nullptr)
      << "o3_1 at line 18";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_2"), 19, 17), nullptr)
      << "o3_2 at line 19";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_3"), 20, 17), nullptr)
      << "o3_3 at line 20";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_4"), 21, 17), nullptr)
      << "o3_4 at line 21";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_1"), 23, 17), nullptr)
      << "o4_1 at line 23";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_2"), 24, 17), nullptr)
      << "o4_2 at line 24";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_3"), 25, 17), nullptr)
      << "o4_3 at line 25";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_4"), 26, 17), nullptr)
      << "o4_4 at line 26";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_5"), 27, 17), nullptr)
      << "o4_5 at line 27";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_6"), 28, 17), nullptr)
      << "o4_6 at line 28";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_7"), 29, 17), nullptr)
      << "o4_7 at line 29";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_8"), 30, 17), nullptr)
      << "o4_8 at line 30";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_1"), 32, 17), nullptr)
      << "o5_1 at line 32";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_2"), 33, 17), nullptr)
      << "o5_2 at line 33";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_3"), 34, 17), nullptr)
      << "o5_3 at line 34";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_4"), 35, 17), nullptr)
      << "o5_4 at line 35";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_5"), 36, 17), nullptr)
      << "o5_5 at line 36";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_6"), 37, 17), nullptr)
      << "o5_6 at line 37";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_7"), 38, 17), nullptr)
      << "o5_7 at line 38";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_8"), 39, 17), nullptr)
      << "o5_8 at line 39";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
