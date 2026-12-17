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
// Arguments: class_member_test_42.hlc
// Source: tests/Google/generic/member/class_member_test_42.sv
//
// CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// CompUndefinedMember: this.<name> shall name a property or method of the class (Sec 8.11); the class
// declares no such member.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest42Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_42.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberTest42Test, ReportsCompUndefinedInterface) {
  // line 7: function new (string name, virtual time_if vif);
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("time_if"), 7, 36), nullptr)
      << "time_if at line 7";
}

TEST_F(ClassMemberTest42Test, ReportsCompUndefinedMember) {
  // line 8: this.name = name;
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("name"), 8, 8), nullptr) << "name at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
