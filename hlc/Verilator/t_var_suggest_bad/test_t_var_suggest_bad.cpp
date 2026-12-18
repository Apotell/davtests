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
// Arguments: t_var_suggest_bad.hlc
// Source: tests/Verilator/t_var_suggest_bad.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarSuggestBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_suggest_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarSuggestBadTest, ReportsCompUndefinedVariable) {
  // line 12: if (foobat) $stop;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("foobat"), 12, 11), nullptr)
      << "foobat at line 12";
  // line 13: boobat;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("boobat"), 13, 7), nullptr)
      << "boobat at line 13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
