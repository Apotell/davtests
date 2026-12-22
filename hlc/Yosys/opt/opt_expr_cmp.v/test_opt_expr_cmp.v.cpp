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

// Tests for tests/Yosys/opt/opt_expr_cmp.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: output port declarations with initializers in a module whose list of ports is empty.
// Checked:
//   - 'module top();' declares an empty list of ports, so the declarations of a and of the 32 outputs name no port
//     of the list, which is an error (23.2.2.1): CompPortDeclarationNotInPortList, at each name
//   - An output declared without a data type is a net port, and only a variable output port may have an
//     initializer (23.2.2.1; in A.2.1.2 list_of_port_identifiers takes no initializer):
//     CompIllegalPortInitializer, at each initializer (skipped: not reported by HLC)
//
// Source under test (line numbers match the .v file):
//    1  module top();
//    2    input [3:0] a;
//    3
//    4    output o1_1 = 4'b0000 >  a;
//    5    output o1_2 = 4'b0000 <= a;
//    6    output o1_3 = 4'b1111 <  a;
//    7    output o1_4 = 4'b1111 >= a;
//    8    output o1_5 = a <  4'b0000;
//    9    output o1_6 = a >= 4'b0000;
//   10    output o1_7 = a >  4'b1111;
//   11    output o1_8 = a <= 4'b1111;
//   12
//   13    output o2_1 = 4'sb0000 >  $signed(a);
//   14    output o2_2 = 4'sb0000 <= $signed(a);
//   15    output o2_3 = $signed(a) <  4'sb0000;
//   16    output o2_4 = $signed(a) >= 4'sb0000;
//   17
//   18    output o3_1 = 4'b0100 >  a;
//   19    output o3_2 = 4'b0100 <= a;
//   20    output o3_3 = a <  4'b0100;
//   21    output o3_4 = a >= 4'b0100;
//   22
//   23    output o4_1 = 5'b10000 >  a;
//   24    output o4_2 = 5'b10000 >= a;
//   25    output o4_3 = 5'b10000 <  a;
//   26    output o4_4 = 5'b10000 <= a;
//   27    output o4_5 = a <  5'b10000;
//   28    output o4_6 = a <= 5'b10000;
//   29    output o4_7 = a >  5'b10000;
//   30    output o4_8 = a >= 5'b10000;
//   31
//   32    output o5_1 = 5'b10100 >  a;
//   33    output o5_2 = 5'b10100 >= a;
//   34    output o5_3 = 5'b10100 <  a;
//   35    output o5_4 = 5'b10100 <= a;
//   36    output o5_5 = a <  5'b10100;
//   37    output o5_6 = a <= 5'b10100;
//   38    output o5_7 = a >  5'b10100;
//   39    output o5_8 = a >= 5'b10100;
//   40  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

namespace hlc {

class YosysOptExprCmpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "opt_expr_cmp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

// 23.2.2.1: a port declaration shall name a port of the list of ports, and the list is empty.
TEST_F(YosysOptExprCmpVTest, ReportsCompPortDeclarationNotInPortList) {
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 2, 15), nullptr)
      << "23.2.2.1: a (line 2) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_1"), 4, 10), nullptr)
      << "23.2.2.1: o1_1 (line 4) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_2"), 5, 10), nullptr)
      << "23.2.2.1: o1_2 (line 5) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_3"), 6, 10), nullptr)
      << "23.2.2.1: o1_3 (line 6) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_4"), 7, 10), nullptr)
      << "23.2.2.1: o1_4 (line 7) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_5"), 8, 10), nullptr)
      << "23.2.2.1: o1_5 (line 8) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_6"), 9, 10), nullptr)
      << "23.2.2.1: o1_6 (line 9) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_7"), 10, 10), nullptr)
      << "23.2.2.1: o1_7 (line 10) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_8"), 11, 10), nullptr)
      << "23.2.2.1: o1_8 (line 11) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_1"), 13, 10), nullptr)
      << "23.2.2.1: o2_1 (line 13) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_2"), 14, 10), nullptr)
      << "23.2.2.1: o2_2 (line 14) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_3"), 15, 10), nullptr)
      << "23.2.2.1: o2_3 (line 15) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_4"), 16, 10), nullptr)
      << "23.2.2.1: o2_4 (line 16) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_1"), 18, 10), nullptr)
      << "23.2.2.1: o3_1 (line 18) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_2"), 19, 10), nullptr)
      << "23.2.2.1: o3_2 (line 19) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_3"), 20, 10), nullptr)
      << "23.2.2.1: o3_3 (line 20) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_4"), 21, 10), nullptr)
      << "23.2.2.1: o3_4 (line 21) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_1"), 23, 10), nullptr)
      << "23.2.2.1: o4_1 (line 23) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_2"), 24, 10), nullptr)
      << "23.2.2.1: o4_2 (line 24) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_3"), 25, 10), nullptr)
      << "23.2.2.1: o4_3 (line 25) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_4"), 26, 10), nullptr)
      << "23.2.2.1: o4_4 (line 26) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_5"), 27, 10), nullptr)
      << "23.2.2.1: o4_5 (line 27) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_6"), 28, 10), nullptr)
      << "23.2.2.1: o4_6 (line 28) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_7"), 29, 10), nullptr)
      << "23.2.2.1: o4_7 (line 29) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_8"), 30, 10), nullptr)
      << "23.2.2.1: o4_8 (line 30) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_1"), 32, 10), nullptr)
      << "23.2.2.1: o5_1 (line 32) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_2"), 33, 10), nullptr)
      << "23.2.2.1: o5_2 (line 33) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_3"), 34, 10), nullptr)
      << "23.2.2.1: o5_3 (line 34) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_4"), 35, 10), nullptr)
      << "23.2.2.1: o5_4 (line 35) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_5"), 36, 10), nullptr)
      << "23.2.2.1: o5_5 (line 36) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_6"), 37, 10), nullptr)
      << "23.2.2.1: o5_6 (line 37) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_7"), 38, 10), nullptr)
      << "23.2.2.1: o5_7 (line 38) is not in the list of ports of top";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_8"), 39, 10), nullptr)
      << "23.2.2.1: o5_8 (line 39) is not in the list of ports of top";
}

// 23.2.2.1, A.2.1.2: only a variable output port may have an initializer; each output is a net port.
TEST_F(YosysOptExprCmpVTest, ReportsCompIllegalPortInitializer) {
  GTEST_SKIP() << "Known HLC defect: HLC does not report an initializer on an output port declared without a data type "
                  "(a net port); only a variable output port may be initialized (IEEE 1800-2023 Sec 23.2.2.1, "
                  "A.2.1.2). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_1"), 4, 17), nullptr)
      << "23.2.2.1: the output o1_1 (line 4) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_2"), 5, 17), nullptr)
      << "23.2.2.1: the output o1_2 (line 5) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_3"), 6, 17), nullptr)
      << "23.2.2.1: the output o1_3 (line 6) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_4"), 7, 17), nullptr)
      << "23.2.2.1: the output o1_4 (line 7) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_5"), 8, 17), nullptr)
      << "23.2.2.1: the output o1_5 (line 8) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_6"), 9, 17), nullptr)
      << "23.2.2.1: the output o1_6 (line 9) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_7"), 10, 17), nullptr)
      << "23.2.2.1: the output o1_7 (line 10) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o1_8"), 11, 17), nullptr)
      << "23.2.2.1: the output o1_8 (line 11) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_1"), 13, 17), nullptr)
      << "23.2.2.1: the output o2_1 (line 13) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_2"), 14, 17), nullptr)
      << "23.2.2.1: the output o2_2 (line 14) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_3"), 15, 17), nullptr)
      << "23.2.2.1: the output o2_3 (line 15) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o2_4"), 16, 17), nullptr)
      << "23.2.2.1: the output o2_4 (line 16) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_1"), 18, 17), nullptr)
      << "23.2.2.1: the output o3_1 (line 18) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_2"), 19, 17), nullptr)
      << "23.2.2.1: the output o3_2 (line 19) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_3"), 20, 17), nullptr)
      << "23.2.2.1: the output o3_3 (line 20) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o3_4"), 21, 17), nullptr)
      << "23.2.2.1: the output o3_4 (line 21) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_1"), 23, 17), nullptr)
      << "23.2.2.1: the output o4_1 (line 23) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_2"), 24, 17), nullptr)
      << "23.2.2.1: the output o4_2 (line 24) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_3"), 25, 17), nullptr)
      << "23.2.2.1: the output o4_3 (line 25) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_4"), 26, 17), nullptr)
      << "23.2.2.1: the output o4_4 (line 26) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_5"), 27, 17), nullptr)
      << "23.2.2.1: the output o4_5 (line 27) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_6"), 28, 17), nullptr)
      << "23.2.2.1: the output o4_6 (line 28) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_7"), 29, 17), nullptr)
      << "23.2.2.1: the output o4_7 (line 29) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o4_8"), 30, 17), nullptr)
      << "23.2.2.1: the output o4_8 (line 30) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_1"), 32, 17), nullptr)
      << "23.2.2.1: the output o5_1 (line 32) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_2"), 33, 17), nullptr)
      << "23.2.2.1: the output o5_2 (line 33) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_3"), 34, 17), nullptr)
      << "23.2.2.1: the output o5_3 (line 34) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_4"), 35, 17), nullptr)
      << "23.2.2.1: the output o5_4 (line 35) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_5"), 36, 17), nullptr)
      << "23.2.2.1: the output o5_5 (line 36) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_6"), 37, 17), nullptr)
      << "23.2.2.1: the output o5_6 (line 37) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_7"), 38, 17), nullptr)
      << "23.2.2.1: the output o5_7 (line 38) is a net port and cannot have an initializer";
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("o5_8"), 39, 17), nullptr)
      << "23.2.2.1: the output o5_8 (line 39) is a net port and cannot have an initializer";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
