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
// Arguments: map_cmp.v.hlc
// Source: tests/Yosys/lut/map_cmp.v
//
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class MapCmpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "map_cmp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MapCmpVTest, ReportsCompPortDeclarationNotInPortList) {
  // line 3: input [LUT_WIDTH-1:0] a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 3, 24), nullptr)
      << "a at line 3";
  // line 5: output o1_1 = {(LUT_WIDTH/2){2'b10}} <= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_1"), 5, 9), nullptr)
      << "o1_1 at line 5";
  // line 6: output o1_2 = {(LUT_WIDTH/2){2'b10}} < a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_2"), 6, 9), nullptr)
      << "o1_2 at line 6";
  // line 7: output o1_3 = {(LUT_WIDTH/2){2'b10}} >= a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_3"), 7, 9), nullptr)
      << "o1_3 at line 7";
  // line 8: output o1_4 = {(LUT_WIDTH/2){2'b10}} > a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_4"), 8, 9), nullptr)
      << "o1_4 at line 8";
  // line 9: output o1_5 = {(LUT_WIDTH/2){2'b10}} == a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_5"), 9, 9), nullptr)
      << "o1_5 at line 9";
  // line 10: output o1_6 = {(LUT_WIDTH/2){2'b10}} != a;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o1_6"), 10, 9), nullptr)
      << "o1_6 at line 10";
  // line 12: output o2_1 = a <= {(LUT_WIDTH/2){2'b10}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_1"), 12, 9), nullptr)
      << "o2_1 at line 12";
  // line 13: output o2_2 = a < {(LUT_WIDTH/2){2'b10}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_2"), 13, 9), nullptr)
      << "o2_2 at line 13";
  // line 14: output o2_3 = a >= {(LUT_WIDTH/2){2'b10}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_3"), 14, 9), nullptr)
      << "o2_3 at line 14";
  // line 15: output o2_4 = a > {(LUT_WIDTH/2){2'b10}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_4"), 15, 9), nullptr)
      << "o2_4 at line 15";
  // line 16: output o2_5 = a == {(LUT_WIDTH/2){2'b10}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_5"), 16, 9), nullptr)
      << "o2_5 at line 16";
  // line 17: output o2_6 = a != {(LUT_WIDTH/2){2'b10}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o2_6"), 17, 9), nullptr)
      << "o2_6 at line 17";
  // line 19: output o3_1 = {(LUT_WIDTH/2){2'sb01}} <= $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_1"), 19, 9), nullptr)
      << "o3_1 at line 19";
  // line 20: output o3_2 = {(LUT_WIDTH/2){2'sb01}} < $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_2"), 20, 9), nullptr)
      << "o3_2 at line 20";
  // line 21: output o3_3 = {(LUT_WIDTH/2){2'sb01}} >= $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_3"), 21, 9), nullptr)
      << "o3_3 at line 21";
  // line 22: output o3_4 = {(LUT_WIDTH/2){2'sb01}} > $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_4"), 22, 9), nullptr)
      << "o3_4 at line 22";
  // line 23: output o3_5 = {(LUT_WIDTH/2){2'sb01}} == $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_5"), 23, 9), nullptr)
      << "o3_5 at line 23";
  // line 24: output o3_6 = {(LUT_WIDTH/2){2'sb01}} != $signed(a);
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o3_6"), 24, 9), nullptr)
      << "o3_6 at line 24";
  // line 26: output o4_1 = $signed(a) <= {LUT_WIDTH{1'sb0}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_1"), 26, 9), nullptr)
      << "o4_1 at line 26";
  // line 27: output o4_2 = $signed(a) < {LUT_WIDTH{1'sb0}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_2"), 27, 9), nullptr)
      << "o4_2 at line 27";
  // line 28: output o4_3 = $signed(a) >= {LUT_WIDTH{1'sb0}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_3"), 28, 9), nullptr)
      << "o4_3 at line 28";
  // line 29: output o4_4 = $signed(a) > {LUT_WIDTH{1'sb0}};
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("o4_4"), 29, 9), nullptr)
      << "o4_4 at line 29";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
