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
// Arguments: CastUnsigned.hlc
// Source: tests/CastUnsigned/dut.sv
//
// CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CastUnsignedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CastUnsigned.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CastUnsignedTest, ReportsCompUndefinedInterface) {
  // line 3: typedef virtual blah_if#(N) foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 3, 19), nullptr)
      << "blah_if at line 3";
}

TEST_F(CastUnsignedTest, ReportsCompUndefinedVariable) {
  // line 3: typedef virtual blah_if#(N) foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 3, 28), nullptr) << "N at line 3";
  // line 8: if (setup_received == string'(i)) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("setup_received"), 8, 11), nullptr)
      << "setup_received at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 8, 37), nullptr) << "i at line 8";
  // line 9: hw2reg.stall = unsigned'(i);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 9, 34), nullptr) << "i at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
