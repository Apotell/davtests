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
// Arguments: class_member_test_49.hlc
// Source: tests/Google/generic/member/class_member_test_49.sv
//
// CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest49Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_49.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberTest49Test, ReportsCompUndefinedInterface) {
  // line 7: virtual splinterface grinterface, winterface;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("splinterface"), 7, 9), nullptr)
      << "splinterface at line 7";
  // line 8: virtual interface foo_if bar_if, baz_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("foo_if"), 8, 19), nullptr)
      << "foo_if at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
