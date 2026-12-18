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
// Arguments: issue_01217.hlc
// Source: tests/YosysTests/regression/issue_01217/top.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue01217Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_01217.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue01217Test, ReportsCompUndefinedVariable) {
  // line 6: goliath = 4;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("goliath"), 6, 3), nullptr)
      << "goliath at line 6";
  // line 9: david = goliath;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("goliath"), 9, 11), nullptr)
      << "goliath at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
