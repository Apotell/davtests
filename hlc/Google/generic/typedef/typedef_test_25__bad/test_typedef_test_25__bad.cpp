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
// Arguments: typedef_test_25__bad.hlc
// Source: tests/Google/generic/typedef/typedef_test_25__bad.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TypedefTest25BadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "typedef_test_25__bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TypedefTest25BadTest, ReportsCompUndefinedVariable) {
  // line 21: reg [A-1:0] addr;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 21, 9), nullptr) << "A at line 21";
  // line 22: reg [D-1:0] data;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("D"), 22, 8), nullptr) << "D at line 22";
  // line 24: reg [E-1:0] ecc;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("E"), 24, 9), nullptr) << "E at line 24";
  // line 26: reg [M-1:0] mask;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("M"), 26, 10), nullptr) << "M at line 26";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
