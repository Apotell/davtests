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
// Arguments: t_flag_errorlimit_bad.hlc
// Source: tests/Verilator/t_flag_errorlimit_bad.v
//
// CompMultiplyDefinedVariable: within a name space it shall be illegal to redeclare a name (Sec 3.13);
// inside a function, it shall be illegal to declare an object with the name of the function (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TFlagErrorlimitBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_flag_errorlimit_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TFlagErrorlimitBadTest, ReportsCompMultiplyDefinedVariable) {
  // line 9: int u1;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("u1"), 9, 8), nullptr) << "u1 at line 9";
  // line 10: int u1;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("u1"), 10, 8), nullptr)
      << "u1 at line 10";
  // line 11: int u1;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("u1"), 11, 8), nullptr)
      << "u1 at line 11";
  // line 12: int u1;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("u1"), 12, 8), nullptr)
      << "u1 at line 12";
  // line 13: int u1;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("u1"), 13, 8), nullptr)
      << "u1 at line 13";
  // line 14: int u1;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("u1"), 14, 8), nullptr)
      << "u1 at line 14";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
