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
// Arguments: Attributes.hlc
// Source: tests/Attributes/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AttributesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Attributes.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AttributesTest, ReportsCompUndefinedVariable) {
  // line 29: case (a)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 29, 11), nullptr) << "a at line 29";
  // line 31: b = 0;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 31, 9), nullptr) << "b at line 31";
  // line 33: b = 1;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 33, 9), nullptr) << "b at line 33";
  // line 35: b = 0;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 35, 9), nullptr) << "b at line 35";
  // line 22: assign blah = pieces0 & (* src = "attacks-qbb.py:34" *) b ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("pieces0"), 22, 18), nullptr)
      << "pieces0 at line 22";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 22, 61), nullptr) << "b at line 22";
  // line 24: assign \$37 = empty2 <<< (* src = "attacks-qbb.py:38" *) 4'h9;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("empty2"), 24, 24), nullptr)
      << "empty2 at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
