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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: opt_expr_cmp.v.hlc
// Source: tests/Yosys/opt/opt_expr_cmp.v
//
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class OptExprCmpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "opt_expr_cmp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(OptExprCmpVTest, ReportsCompPortDeclarationNotInPortList) {
  // line 2: input [3:0] a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 2, 15), nullptr)
      << "a at line 2";
  // line 4: output o1_1 = 4'b0000 > a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_1"), 4, 10), nullptr)
      << "o1_1 at line 4";
  // line 5: output o1_2 = 4'b0000 <= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_2"), 5, 10), nullptr)
      << "o1_2 at line 5";
  // line 6: output o1_3 = 4'b1111 < a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_3"), 6, 10), nullptr)
      << "o1_3 at line 6";
  // line 7: output o1_4 = 4'b1111 >= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_4"), 7, 10), nullptr)
      << "o1_4 at line 7";
  // line 8: output o1_5 = a < 4'b0000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_5"), 8, 10), nullptr)
      << "o1_5 at line 8";
  // line 9: output o1_6 = a >= 4'b0000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_6"), 9, 10), nullptr)
      << "o1_6 at line 9";
  // line 10: output o1_7 = a > 4'b1111;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_7"), 10, 10), nullptr)
      << "o1_7 at line 10";
  // line 11: output o1_8 = a <= 4'b1111;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_8"), 11, 10), nullptr)
      << "o1_8 at line 11";
  // line 13: output o2_1 = 4'sb0000 > $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_1"), 13, 10), nullptr)
      << "o2_1 at line 13";
  // line 14: output o2_2 = 4'sb0000 <= $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_2"), 14, 10), nullptr)
      << "o2_2 at line 14";
  // line 15: output o2_3 = $signed(a) < 4'sb0000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_3"), 15, 10), nullptr)
      << "o2_3 at line 15";
  // line 16: output o2_4 = $signed(a) >= 4'sb0000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_4"), 16, 10), nullptr)
      << "o2_4 at line 16";
  // line 18: output o3_1 = 4'b0100 > a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_1"), 18, 10), nullptr)
      << "o3_1 at line 18";
  // line 19: output o3_2 = 4'b0100 <= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_2"), 19, 10), nullptr)
      << "o3_2 at line 19";
  // line 20: output o3_3 = a < 4'b0100;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_3"), 20, 10), nullptr)
      << "o3_3 at line 20";
  // line 21: output o3_4 = a >= 4'b0100;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_4"), 21, 10), nullptr)
      << "o3_4 at line 21";
  // line 23: output o4_1 = 5'b10000 > a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_1"), 23, 10), nullptr)
      << "o4_1 at line 23";
  // line 24: output o4_2 = 5'b10000 >= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_2"), 24, 10), nullptr)
      << "o4_2 at line 24";
  // line 25: output o4_3 = 5'b10000 < a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_3"), 25, 10), nullptr)
      << "o4_3 at line 25";
  // line 26: output o4_4 = 5'b10000 <= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_4"), 26, 10), nullptr)
      << "o4_4 at line 26";
  // line 27: output o4_5 = a < 5'b10000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_5"), 27, 10), nullptr)
      << "o4_5 at line 27";
  // line 28: output o4_6 = a <= 5'b10000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_6"), 28, 10), nullptr)
      << "o4_6 at line 28";
  // line 29: output o4_7 = a > 5'b10000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_7"), 29, 10), nullptr)
      << "o4_7 at line 29";
  // line 30: output o4_8 = a >= 5'b10000;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_8"), 30, 10), nullptr)
      << "o4_8 at line 30";
  // line 32: output o5_1 = 5'b10100 > a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_1"), 32, 10), nullptr)
      << "o5_1 at line 32";
  // line 33: output o5_2 = 5'b10100 >= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_2"), 33, 10), nullptr)
      << "o5_2 at line 33";
  // line 34: output o5_3 = 5'b10100 < a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_3"), 34, 10), nullptr)
      << "o5_3 at line 34";
  // line 35: output o5_4 = 5'b10100 <= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_4"), 35, 10), nullptr)
      << "o5_4 at line 35";
  // line 36: output o5_5 = a < 5'b10100;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_5"), 36, 10), nullptr)
      << "o5_5 at line 36";
  // line 37: output o5_6 = a <= 5'b10100;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_6"), 37, 10), nullptr)
      << "o5_6 at line 37";
  // line 38: output o5_7 = a > 5'b10100;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_7"), 38, 10), nullptr)
      << "o5_7 at line 38";
  // line 39: output o5_8 = a >= 5'b10100;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o5_8"), 39, 10), nullptr)
      << "o5_8 at line 39";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
