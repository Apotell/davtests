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
// Arguments: BindVarsAndEnum.hlc
// Source: tests/BindVarsAndEnum/dut.sv
//
// CompIllegalNetDataType: an input port without a port kind defaults to a net (Sec 23.2.2.3), and the
// data type of a net shall be a 4-state type (Sec 6.7.1); bit is 2-state.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BindVarsAndEnumTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BindVarsAndEnum.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BindVarsAndEnumTest, ReportsCompIllegalNetDataType) {
  // line 1: module conditional_Fsm ( input bit reset,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("reset"), 1, 36), nullptr)
      << "reset at line 1";
  // line 2: input bit increment,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("increment"), 2, 13), nullptr)
      << "increment at line 2";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
