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
// Arguments: class_member_test_43.hlc
// Source: tests/Google/generic/member/class_member_test_43.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
// CompUndefinedMember: this.<name> shall name a property or method of the class (Sec 8.11); the class
// declares no such member.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest43Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_43.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberTest43Test, ReportsUnsupportedTypespec) {
  // line 7: function new (foo::bar name,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("foo::bar"), 7, 15), nullptr)
      << "foo::bar at line 7";
  // line 9: baz#(M,N)::foo bar, bit [K:0] b);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("baz #(M, N)::foo"), 9, 5), nullptr)
      << "baz #(M, N)::foo at line 9";
}

TEST_F(ClassMemberTest43Test, ReportsCompUndefinedInterface) {
  // line 8: virtual interface time_if vif,
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("time_if"), 8, 23), nullptr)
      << "time_if at line 8";
}

TEST_F(ClassMemberTest43Test, ReportsCompUndefinedVariable) {
  // line 9: baz#(M,N)::foo bar, bit [K:0] b);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("K"), 9, 30), nullptr) << "K at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("M"), 9, 10), nullptr) << "M at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 9, 12), nullptr) << "N at line 9";
}

TEST_F(ClassMemberTest43Test, ReportsCompUndefinedMember) {
  // line 10: this.name = name;
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("name"), 10, 8), nullptr) << "name at line 10";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
