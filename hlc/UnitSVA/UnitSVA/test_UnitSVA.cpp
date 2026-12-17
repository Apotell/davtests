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
// Arguments: UnitSVA.hlc
// Source: tests/UnitSVA/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitSVATest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitSVA.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitSVATest, ReportsCompUndefinedVariable) {
  // line 3: assert property (up ##[*] up |=> cnt == $past(cnt, 2) + 8'd 2);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 3, 18), nullptr) << "up at line 3";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 3, 27), nullptr) << "up at line 3";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 3, 34), nullptr) << "cnt at line 3";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 3, 47), nullptr) << "cnt at line 3";
  // line 5: assert property (up ##1 up |=> cnt == $past(cnt, 2) + 8'd 2);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 5, 18), nullptr) << "up at line 5";
  // Sampled: 25 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
