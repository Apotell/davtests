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
// Arguments: class_member_test_50.hlc
// Source: tests/Google/generic/member/class_member_test_50.sv
//
// CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest50Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_50.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberTest50Test, ReportsCompUndefinedInterface) {
  // line 7: virtual hinterface.some_mod_port winterface;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("hinterface"), 7, 9), nullptr)
      << "hinterface at line 7";
  // line 8: virtual interface foo_if #(J,K) bar_if, baz_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("foo_if"), 8, 19), nullptr)
      << "foo_if at line 8";
  // line 9: virtual disinterface#(.N(N)).some_mod_port blinterface;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("disinterface"), 9, 9), nullptr)
      << "disinterface at line 9";
}

TEST_F(ClassMemberTest50Test, ReportsCompUndefinedVariable) {
  // line 8: virtual interface foo_if #(J,K) bar_if, baz_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("J"), 8, 28), nullptr) << "J at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("K"), 8, 30), nullptr) << "K at line 8";
  // line 9: virtual disinterface#(.N(N)).some_mod_port blinterface;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 9, 26), nullptr) << "N at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
