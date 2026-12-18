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
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 5, 25), nullptr) << "up at line 5";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 5, 32), nullptr) << "cnt at line 5";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 5, 45), nullptr) << "cnt at line 5";
  // line 7: assert property (up ##[1:$] up |=> cnt == $past(cnt, 2) + 8'd 2);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 7, 18), nullptr) << "up at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 7, 29), nullptr) << "up at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 7, 36), nullptr) << "cnt at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 7, 49), nullptr) << "cnt at line 7";
  // line 9: assert property (up [*2] |=> cnt == $past(cnt, 2) + 8'd 2);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 9, 18), nullptr) << "up at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 9, 30), nullptr) << "cnt at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 9, 43), nullptr) << "cnt at line 9";
  // line 11: assert property (up [*n] |=> cnt == $past(cnt, 2) + 8'd 2);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("up"), 11, 18), nullptr) << "up at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("n"), 11, 23), nullptr) << "n at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 11, 30), nullptr) << "cnt at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cnt"), 11, 43), nullptr) << "cnt at line 11";
  // line 14: a |=> b throughout (c ##1 d)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 14, 3), nullptr) << "a at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 14, 9), nullptr) << "b at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("c"), 14, 23), nullptr) << "c at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("d"), 14, 29), nullptr) << "d at line 14";
  // line 18: @(posedge clk_i) LockIn |-> lock_d |=> req_tmp == req_q)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk_i"), 18, 23), nullptr)
      << "clk_i at line 18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("LockIn"), 18, 30), nullptr)
      << "LockIn at line 18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("lock_d"), 18, 41), nullptr)
      << "lock_d at line 18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("req_tmp"), 18, 52), nullptr)
      << "req_tmp at line 18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("req_q"), 18, 63), nullptr)
      << "req_q at line 18";
  // line 22: b |=> ##5 d
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 22, 7), nullptr) << "b at line 22";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("d"), 22, 17), nullptr) << "d at line 22";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
