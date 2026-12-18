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
// Arguments: t_enum_size.hlc
// Source: tests/Verilator/t_enum_size.v
//
// EnumConstSizeMismatch: it shall be an error if a sized literal used as an enum value has a size
// different from the base type of the enum (Sec 6.19).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TEnumSizeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_enum_size.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TEnumSizeTest, ReportsEnumConstSizeMismatch) {
  // line 13: typedef enum logic[2:0] {P=0, W=1'b1, E, N, S} Dirs;
  EXPECT_NE(findEvent(EventType::EnumConstSizeMismatch, std::string_view("W"), 13, 34), nullptr) << "W at line 13";
  // line 15: typedef enum integer {UP=0, UW=1'b1} UNSIZED;
  EXPECT_NE(findEvent(EventType::EnumConstSizeMismatch, std::string_view("UW"), 15, 32), nullptr) << "UW at line 15";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
