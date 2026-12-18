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
// Arguments: forever-disable.v.hlc
// Source: tests/UtdSV/forever-disable.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ForeverDisableVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "forever-disable.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ForeverDisableVTest, ReportsCompUndefinedVariable) {
  // line 5: i = 0;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 5, 5), nullptr) << "i at line 5";
  // line 7: if (i==a)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 7, 13), nullptr) << "i at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 7, 16), nullptr) << "a at line 7";
  // line 9: #1 i = i + 1;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 9, 12), nullptr) << "i at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 9, 16), nullptr) << "i at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
