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
// Arguments: DefaultNetType.hlc
// Source: tests/DefaultNetType/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DefaultNetTypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DefaultNetType.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DefaultNetTypeTest, ReportsCompUndefinedVariable) {
  // line 16: assign b=a;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 16, 8), nullptr) << "b at line 16";
  // line 32: always_ff @(posedge clock)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clock"), 32, 21), nullptr)
      << "clock at line 32";
  // line 33: if(clear) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clear"), 33, 4), nullptr)
      << "clear at line 33";
  // line 40: case(mode)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("mode"), 40, 14), nullptr)
      << "mode at line 40";
  // line 41: MODE_A: operation = READ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("operation"), 41, 21), nullptr)
      << "operation at line 41";
  // line 42: MODE_B: operation = WRITE;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("operation"), 42, 21), nullptr)
      << "operation at line 42";
  // line 43: default: operation = NONE;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("operation"), 43, 22), nullptr)
      << "operation at line 43";
  // line 47: M1 m1(b);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 47, 7), nullptr) << "b at line 47";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
