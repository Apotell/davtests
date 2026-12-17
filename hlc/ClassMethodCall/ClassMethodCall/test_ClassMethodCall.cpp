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
// Arguments: ClassMethodCall.hlc
// Source: tests/ClassMethodCall/dut.sv
//
// CompExternPrototypeMismatch: the class declares an extern prototype new(int a) and also a body
// new(int b) with a different formal name; the body shall match its prototype (Sec 8.24).
// CompUnusedReturnValue: calling a nonvoid function as a statement is legal but shall issue a warning
// (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMethodCallTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassMethodCall.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMethodCallTest, ReportsCompExternPrototypeMismatch) {
  // line 29: function new (int b);
  EXPECT_NE(findEvent(EventType::CompExternPrototypeMismatch, std::string_view("new"), 29, 5), nullptr)
      << "new at line 29";
}

TEST_F(ClassMethodCallTest, ReportsCompUnusedReturnValue) {
  // line 26: f1();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f1"), 26, 7), nullptr) << "f1 at line 26";
  // line 30: f1();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f1"), 30, 5), nullptr) << "f1 at line 30";
  // line 31: f2();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f2"), 31, 5), nullptr) << "f2 at line 31";
  // line 49: open.f1();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f1"), 49, 9), nullptr) << "f1 at line 49";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
