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
// Arguments: AssignPlus.hlc
// Source: tests/AssignPlus/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AssignPlusTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "AssignPlus.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AssignPlusTest, ReportsCompUndefinedVariable) {
  // line 7: assign w_data_li[i] = is_clear ? bht_init_lp[0] : ~correct_i;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("w_data_li"), 7, 14), nullptr)
      << "w_data_li at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("is_clear"), 7, 31), nullptr)
      << "is_clear at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bht_init_lp"), 7, 42), nullptr)
      << "bht_init_lp at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("correct_i"), 7, 60), nullptr)
      << "correct_i at line 7";
  // line 8: assign w_data_li[i+1] = is_clear ? bht_init_lp[1] : val_i[i+1] ^ (~correct_i & val_i[i]);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("w_data_li"), 8, 14), nullptr)
      << "w_data_li at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("is_clear"), 8, 31), nullptr)
      << "is_clear at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bht_init_lp"), 8, 42), nullptr)
      << "bht_init_lp at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("val_i"), 8, 59), nullptr)
      << "val_i at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("correct_i"), 8, 74), nullptr)
      << "correct_i at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("val_i"), 8, 86), nullptr)
      << "val_i at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
