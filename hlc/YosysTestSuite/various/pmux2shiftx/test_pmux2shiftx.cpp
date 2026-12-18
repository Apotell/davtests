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
// Arguments: pmux2shiftx.hlc
// Source: tests/YosysTestSuite/various/pmux2shiftx.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Pmux2shiftxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pmux2shiftx.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Pmux2shiftxTest, ReportsIllegalWireLhs) {
  // line 39: 4: o <= i[0];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o"), 39, 8), nullptr) << "o at line 39";
  // line 40: 3: o <= i[2];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o"), 40, 8), nullptr) << "o at line 40";
  // line 41: 7: o <= i[3];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o"), 41, 8), nullptr) << "o at line 41";
  // line 42: default: o <= 1'b0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o"), 42, 14), nullptr) << "o at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
