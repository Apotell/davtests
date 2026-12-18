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
// Arguments: YosysBigSimAmber23.hlc
// Source: tests/YosysBigSim/amber23/rtl/a23_functions.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysBigSimAmber23Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysBigSimAmber23.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysBigSimAmber23Test, ReportsCompUndefinedVariable) {
  // line 88: fn_status_bits_mode == SVC ? 1'd1 << OH_SVC :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("SVC"), 88, 28), nullptr) << "SVC at line 88";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("OH_SVC"), 88, 43), nullptr)
      << "OH_SVC at line 88";
  // line 89: fn_status_bits_mode == IRQ ? 1'd1 << OH_IRQ :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("IRQ"), 89, 28), nullptr) << "IRQ at line 89";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("OH_IRQ"), 89, 43), nullptr)
      << "OH_IRQ at line 89";
  // line 90: fn_status_bits_mode == FIRQ ? 1'd1 << OH_FIRQ :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("FIRQ"), 90, 28), nullptr)
      << "FIRQ at line 90";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("OH_FIRQ"), 90, 43), nullptr)
      << "OH_FIRQ at line 90";
  // line 91: 1'd1 << OH_USR ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("OH_USR"), 91, 43), nullptr)
      << "OH_USR at line 91";
  // line 102: mode_name = mode == USR ? "User " :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("USR"), 102, 24), nullptr)
      << "USR at line 102";
  // line 103: mode == SVC ? "Supervisor " :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("SVC"), 103, 24), nullptr)
      << "SVC at line 103";
  // line 104: mode == IRQ ? "Interrupt " :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("IRQ"), 104, 24), nullptr)
      << "IRQ at line 104";
  // line 105: mode == FIRQ ? "Fast Interrupt" :
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("FIRQ"), 105, 24), nullptr)
      << "FIRQ at line 105";
  // line 136: = ( condition == AL ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("AL"), 136, 33), nullptr) << "AL at line 136";
  // line 137: ( condition == EQ && flags[2] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("EQ"), 137, 33), nullptr) << "EQ at line 137";
  // line 138: ( condition == NE && !flags[2] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("NE"), 138, 33), nullptr) << "NE at line 138";
  // line 139: ( condition == CS && flags[1] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("CS"), 139, 33), nullptr) << "CS at line 139";
  // line 140: ( condition == CC && !flags[1] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("CC"), 140, 33), nullptr) << "CC at line 140";
  // line 141: ( condition == MI && flags[3] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("MI"), 141, 33), nullptr) << "MI at line 141";
  // line 142: ( condition == PL && !flags[3] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PL"), 142, 33), nullptr) << "PL at line 142";
  // line 143: ( condition == VS && flags[0] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("VS"), 143, 33), nullptr) << "VS at line 143";
  // line 144: ( condition == VC && !flags[0] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("VC"), 144, 33), nullptr) << "VC at line 144";
  // line 146: ( condition == HI && flags[1] && !flags[2] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("HI"), 146, 33), nullptr) << "HI at line 146";
  // line 147: ( condition == LS && (!flags[1] || flags[2]) ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("LS"), 147, 33), nullptr) << "LS at line 147";
  // line 149: ( condition == GE && flags[3] == flags[0] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("GE"), 149, 33), nullptr) << "GE at line 149";
  // line 150: ( condition == LT && flags[3] != flags[0] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("LT"), 150, 33), nullptr) << "LT at line 150";
  // line 152: ( condition == GT && !flags[2] && flags[3] == flags[0] ) ||
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("GT"), 152, 33), nullptr) << "GT at line 152";
  // line 153: ( condition == LE && (flags[2] || flags[3] != flags[0])) ;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("LE"), 153, 33), nullptr) << "LE at line 153";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
