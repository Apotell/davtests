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
// Arguments: class_member_test_51.hlc
// Source: tests/Google/generic/member/class_member_test_51.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest51Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_51.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberTest51Test, ReportsCompUndefinedVariable) {
  // line 8: foreach (foo[i]) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("foo"), 8, 12), nullptr) << "foo at line 8";
  // line 9: y = apply_this(foo[i]);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("y"), 9, 5), nullptr) << "y at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("foo"), 9, 20), nullptr) << "foo at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
