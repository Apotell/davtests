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
// Arguments: UnitQueue.hlc
// Source: tests/UnitQueue/top.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
// CompUnusedReturnValue: calling a nonvoid function as a statement is legal but shall issue a warning
// (Sec 13.4.1).
//
// f is declared without a return type, so it returns an implicit 1-bit logic value (Sec 13.4) and calling
// it as a statement leaves that value unused (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitQueueTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitQueue.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitQueueTest, ReportsCompUndefinedVariable) {
  // line 14: q.push_back(a);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 14, 15), nullptr) << "a at line 14";
  // line 15: q.toto(b);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 15, 10), nullptr) << "b at line 15";
  // line 18: q2.push_back(a);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 18, 16), nullptr) << "a at line 18";
  // line 19: q2.toto(b);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 19, 11), nullptr) << "b at line 19";
}

TEST_F(UnitQueueTest, ReportsCompUnusedReturnValue) {
  // line 16: q2[1].f(ar);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f"), 16, 3), nullptr) << "f at line 16";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
