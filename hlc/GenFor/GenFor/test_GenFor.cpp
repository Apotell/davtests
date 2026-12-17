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
// Arguments: GenFor.hlc
// Source: tests/GenFor/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class GenForTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "GenFor.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(GenForTest, ReportsCompUndefinedVariable) {
  // line 4: for (i = 0; i < 3 ; i = i + 1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 4, 9), nullptr) << "i at line 4";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 4, 24), nullptr) << "i at line 4";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 4, 28), nullptr) << "i at line 4";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 4, 16), nullptr) << "i at line 4";
  // line 5: assign tmp[i] = 1'b1;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("tmp"), 5, 14), nullptr) << "tmp at line 5";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 5, 18), nullptr) << "i at line 5";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
