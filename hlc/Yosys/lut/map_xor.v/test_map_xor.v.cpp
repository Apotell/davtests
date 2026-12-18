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
// Arguments: map_xor.v.hlc
// Source: tests/Yosys/lut/map_xor.v
//
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class MapXorVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "map_xor.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MapXorVTest, ReportsCompPortDeclarationNotInPortList) {
  // line 2: input a, b;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("a"), 2, 11), nullptr)
      << "a at line 2";
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("b"), 2, 14), nullptr)
      << "b at line 2";
  // line 3: output y;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("y"), 3, 12), nullptr)
      << "y at line 3";
}

TEST_F(MapXorVTest, ReportsCompUndefinedVariable) {
  // line 4: assign y = a^b;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 4, 16), nullptr) << "a at line 4";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 4, 18), nullptr) << "b at line 4";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
