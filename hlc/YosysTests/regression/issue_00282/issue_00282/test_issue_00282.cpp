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
// Arguments: issue_00282.hlc
// Source: tests/YosysTests/regression/issue_00282/top.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00282Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00282.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00282Test, ReportsIllegalWireLhs) {
  // line 4: out<=0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 4, 17), nullptr) << "out at line 4";
  // line 9: out<=0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 9, 41), nullptr) << "out at line 9";
  // line 13: out<=1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 13, 41), nullptr) << "out at line 13";
  // line 17: out<=2;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 17, 41), nullptr) << "out at line 17";
  // line 23: out<=3;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 23, 41), nullptr) << "out at line 23";
  // line 27: out<=4;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 27, 41), nullptr) << "out at line 27";
  // line 31: out<=5;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 31, 41), nullptr) << "out at line 31";
  // line 35: out<=6;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 35, 41), nullptr) << "out at line 35";
  // line 39: out<=7;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 39, 41), nullptr) << "out at line 39";
  // line 43: out<=8;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 43, 41), nullptr) << "out at line 43";
  // line 47: out<=9;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 47, 41), nullptr) << "out at line 47";
  // line 51: out<=10;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 51, 41), nullptr) << "out at line 51";
  // line 55: out<=11;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 55, 41), nullptr) << "out at line 55";
  // line 59: out<=12;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 59, 41), nullptr) << "out at line 59";
  // line 65: out<=13;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 65, 41), nullptr) << "out at line 65";
  // line 69: out<=14;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 69, 41), nullptr) << "out at line 69";
  // line 73: out<=15;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 73, 41), nullptr) << "out at line 73";
  // line 77: out<=16;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 77, 41), nullptr) << "out at line 77";
  // line 81: out<=17;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 81, 41), nullptr) << "out at line 81";
  // line 85: out<=18;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 85, 41), nullptr) << "out at line 85";
  // line 89: out<=19;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 89, 41), nullptr) << "out at line 89";
  // line 93: out<=20;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 93, 41), nullptr) << "out at line 93";
  // line 97: out<=21;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 97, 41), nullptr) << "out at line 97";
  // line 101: out<=22;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 101, 41), nullptr) << "out at line 101";
  // line 107: out<=23;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 107, 41), nullptr) << "out at line 107";
  // line 111: out<=24;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 111, 41), nullptr) << "out at line 111";
  // line 115: out<=25;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 115, 41), nullptr) << "out at line 115";
  // line 119: out<=26;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 119, 41), nullptr) << "out at line 119";
  // line 123: out<=27;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 123, 41), nullptr) << "out at line 123";
  // line 127: out<=28;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 127, 41), nullptr) << "out at line 127";
  // line 131: out<=29;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 131, 41), nullptr) << "out at line 131";
  // line 135: out<=30;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 135, 41), nullptr) << "out at line 135";
  // line 139: out<=31;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 139, 41), nullptr) << "out at line 139";
  // line 143: out<=32;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 143, 41), nullptr) << "out at line 143";
  // line 149: out<=33;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 149, 41), nullptr) << "out at line 149";
  // line 153: out<=34;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 153, 41), nullptr) << "out at line 153";
  // line 157: out<=35;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 157, 41), nullptr) << "out at line 157";
  // line 161: out<=36;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 161, 41), nullptr) << "out at line 161";
  // line 165: out<=37;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 165, 41), nullptr) << "out at line 165";
  // line 169: out<=38;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 169, 41), nullptr) << "out at line 169";
  // line 173: out<=39;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 173, 41), nullptr) << "out at line 173";
  // line 177: out<=40;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 177, 41), nullptr) << "out at line 177";
  // line 181: out<=41;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 181, 41), nullptr) << "out at line 181";
  // line 185: out<=42;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 185, 41), nullptr) << "out at line 185";
  // line 191: out<=43;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 191, 41), nullptr) << "out at line 191";
  // line 195: out<=44;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 195, 41), nullptr) << "out at line 195";
  // line 199: out<=45;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 199, 41), nullptr) << "out at line 199";
  // line 203: out<=46;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 203, 41), nullptr) << "out at line 203";
  // line 207: out<=47;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 207, 41), nullptr) << "out at line 207";
  // line 211: out<=48;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 211, 41), nullptr) << "out at line 211";
  // line 215: out<=49;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 215, 41), nullptr) << "out at line 215";
  // line 219: out<=50;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 219, 41), nullptr) << "out at line 219";
  // line 223: out<=51;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 223, 41), nullptr) << "out at line 223";
  // line 227: out<=52;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 227, 41), nullptr) << "out at line 227";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
