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
// Arguments: expression_tostring.v.hlc
// Source: tests/UtdSV/expression_tostring.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ExpressionTostringVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "expression_tostring.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ExpressionTostringVTest, ReportsCompUndefinedVariable) {
  // line 10: assign a = !b;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 10, 17), nullptr) << "b at line 10";
  // line 12: assign cc_mvbr_d = ~(~op_d[1] & ~op_d[0] & op3_d[4] & op3_d[3] |
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op_d"), 12, 27), nullptr)
      << "op_d at line 12";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op_d"), 12, 38), nullptr)
      << "op_d at line 12";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 12, 48), nullptr)
      << "op3_d at line 12";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 12, 59), nullptr)
      << "op3_d at line 12";
  // line 13: op_d[1] & ~op_d[0] & op3_d[5] & ~op3_d[4] &
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op_d"), 13, 18), nullptr)
      << "op_d at line 13";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op_d"), 13, 29), nullptr)
      << "op_d at line 13";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 13, 39), nullptr)
      << "op3_d at line 13";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 13, 51), nullptr)
      << "op3_d at line 13";
  // line 14: op3_d[3] & op3_d[2] & op3_d[1] & op3_d[0] |
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 14, 17), nullptr)
      << "op3_d at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 14, 28), nullptr)
      << "op3_d at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 14, 39), nullptr)
      << "op3_d at line 14";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 14, 50), nullptr)
      << "op3_d at line 14";
  // line 15: op_d[1] & ~op_d[0] & op3_d[5] & op3_d[4] &
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op_d"), 15, 18), nullptr)
      << "op_d at line 15";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op_d"), 15, 29), nullptr)
      << "op_d at line 15";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 15, 39), nullptr)
      << "op3_d at line 15";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 15, 50), nullptr)
      << "op3_d at line 15";
  // line 16: ~op3_d[3] & op3_d[2] & ~op3_d[1] & op3_d[0] &
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 16, 17), nullptr)
      << "op3_d at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 16, 28), nullptr)
      << "op3_d at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 16, 40), nullptr)
      << "op3_d at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("op3_d"), 16, 51), nullptr)
      << "op3_d at line 16";
  // line 17: dtu_dcl_opf2_d);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("dtu_dcl_opf2_d"), 17, 18), nullptr)
      << "dtu_dcl_opf2_d at line 17";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
