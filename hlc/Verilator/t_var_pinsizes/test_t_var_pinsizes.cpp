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
// Arguments: t_var_pinsizes.hlc
// Source: tests/Verilator/t_var_pinsizes.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarPinsizesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_pinsizes.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarPinsizesTest, ReportsIllegalWireLhs) {
  // line 47: o1 <= i1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o1"), 47, 7), nullptr) << "o1 at line 47";
  // line 48: o8 <= i8;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o8"), 48, 7), nullptr) << "o8 at line 48";
  // line 49: o16 <= i16;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o16"), 49, 7), nullptr) << "o16 at line 49";
  // line 50: o32 <= i32;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o32"), 50, 7), nullptr) << "o32 at line 50";
  // line 51: o64 <= i64;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o64"), 51, 7), nullptr) << "o64 at line 51";
  // line 52: o65 <= i65;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o65"), 52, 7), nullptr) << "o65 at line 52";
  // line 53: o128 <= i128;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o128"), 53, 7), nullptr) << "o128 at line 53";
  // line 54: o513 <= i513;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o513"), 54, 7), nullptr) << "o513 at line 54";
  // line 55: obv1 <= ibv1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("obv1"), 55, 7), nullptr) << "obv1 at line 55";
  // line 56: obv16 <= ibv16;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("obv16"), 56, 7), nullptr) << "obv16 at line 56";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
