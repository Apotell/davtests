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
// Arguments: rom.hlc
// Source: tests/YosysTestSuite/arch/ice40/rom.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class RomTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "rom.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(RomTest, ReportsIllegalWireLhs) {
  // line 9: 0 : data = 'h4;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 9, 5), nullptr) << "data at line 9";
  // line 10: 1 : data = 'h9;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 10, 5), nullptr) << "data at line 10";
  // line 11: 2 : data = 'h1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 11, 5), nullptr) << "data at line 11";
  // line 12: 15 : data = 'h8;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 12, 6), nullptr) << "data at line 12";
  // line 13: 16 : data = 'h1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 13, 6), nullptr) << "data at line 13";
  // line 14: 17 : data = 'h0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 14, 6), nullptr) << "data at line 14";
  // line 15: default : data = 'h0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("data"), 15, 11), nullptr) << "data at line 15";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
