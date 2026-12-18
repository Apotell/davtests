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
// Arguments: constmsk_testmap.v.hlc
// Source: tests/Yosys/various/constmsk_testmap.v
//
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ConstmskTestmapVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "constmsk_testmap.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ConstmskTestmapVTest, ReportsCompPortDeclarationNotInPortList) {
  // line 7: input [A_WIDTH-1:0] A;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("A"), 7, 25), nullptr)
      << "A at line 7";
  // line 8: output reg [Y_WIDTH-1:0] Y;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("Y"), 8, 30), nullptr)
      << "Y at line 8";
}

TEST_F(ConstmskTestmapVTest, ReportsCompUndefinedVariable) {
  // line 41: Y = 1;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("Y"), 41, 13), nullptr) << "Y at line 41";
  // line 45: tmp = {A[i], tmp[count_nonconst_bits()-1:1]};
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 45, 28), nullptr) << "A at line 45";
  // line 46: Y = |tmp;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("Y"), 46, 13), nullptr) << "Y at line 46";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
