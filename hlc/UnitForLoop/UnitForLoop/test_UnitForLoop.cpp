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
// Arguments: UnitForLoop.hlc
// Source: tests/UnitForLoop/top.v
//
// CompUnusedReturnValue: calling a nonvoid function as a statement is legal but shall issue a warning
// (Sec 13.4.1).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
//
// A variable declared in a for-loop initialization is local to that loop (Sec 12.7.1), so i and j are
// undefined in the later loops. f2 is declared without a return type, so it returns an implicit 1-bit
// logic value (Sec 13.4) and calling it as a statement leaves that value unused (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitForLoopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitForLoop.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitForLoopTest, ReportsCompUnusedReturnValue) {
  // line 9: f2(i,j);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f2"), 9, 7), nullptr) << "f2 at line 9";
  // line 13: f2(i,j);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f2"), 13, 7), nullptr) << "f2 at line 13";
  // line 17: f2(i,j);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f2"), 17, 2), nullptr) << "f2 at line 17";
  // line 22: f2(i,j);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("f2"), 22, 2), nullptr) << "f2 at line 22";
}

TEST_F(UnitForLoopTest, ReportsCompUndefinedVariable) {
  // line 16: for ( ; j < 8; j++) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 16, 19), nullptr) << "j at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 16, 12), nullptr) << "j at line 16";
  // line 17: f2(i,j);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 17, 5), nullptr) << "i at line 17";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 17, 7), nullptr) << "j at line 17";
  // line 18: f5(i,j);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 18, 4), nullptr) << "i at line 18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 18, 6), nullptr) << "j at line 18";
  // line 22: f2(i,j);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 22, 5), nullptr) << "i at line 22";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 22, 7), nullptr) << "j at line 22";
  // line 23: f6(i,j);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 23, 5), nullptr) << "i at line 23";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 23, 7), nullptr) << "j at line 23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
