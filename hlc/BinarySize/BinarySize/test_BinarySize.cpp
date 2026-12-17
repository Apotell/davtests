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
// Arguments: BinarySize.hlc
// Source: tests/BinarySize/dut.sv
//
// MultipleContAssign: a variable can only be driven by one continuous assignment (Sec 10.3.2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BinarySizeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BinarySize.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BinarySizeTest, ReportsMultipleContAssign) {
  // line 3: assign first = 32'b1;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 3, 10), nullptr) << "first at line 3";
  // line 4: assign first = 1'b0;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 4, 10), nullptr) << "first at line 4";
  // line 5: assign first = 2'b00;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 5, 10), nullptr) << "first at line 5";
  // line 6: assign first = 1'b1;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 6, 10), nullptr) << "first at line 6";
  // line 7: assign first = 2'b01;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 7, 10), nullptr) << "first at line 7";
  // line 8: assign first = 1'bx;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 8, 10), nullptr) << "first at line 8";
  // line 9: assign first = 2'b0x;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 9, 10), nullptr) << "first at line 9";
  // line 10: assign first = 1'bz;
  EXPECT_NE(findEvent(EventType::MultipleContAssign, std::string_view("first"), 10, 10), nullptr) << "first at line 10";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
