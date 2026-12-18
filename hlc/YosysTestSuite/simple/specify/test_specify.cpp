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
// Arguments: specify.hlc
// Source: tests/YosysTestSuite/simple/specify.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SpecifyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "specify.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpecifyTest, ReportsCompUndefinedVariable) {
  // line 9: (A => B) = ( 1 ) ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 9, 2), nullptr) << "A at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 9, 7), nullptr) << "B at line 9";
  // line 10: (A- => B) = ( 1,2 ) ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 10, 2), nullptr) << "A at line 10";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 10, 8), nullptr) << "B at line 10";
  // line 11: (A+ => B) = ( 1,2,3 ) ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 11, 2), nullptr) << "A at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 11, 8), nullptr) << "B at line 11";
  // line 12: (A => B) = (
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 12, 2), nullptr) << "A at line 12";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 12, 7), nullptr) << "B at line 12";
  // line 16: (A => B) = (
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("A"), 16, 2), nullptr) << "A at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("B"), 16, 7), nullptr) << "B at line 16";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
