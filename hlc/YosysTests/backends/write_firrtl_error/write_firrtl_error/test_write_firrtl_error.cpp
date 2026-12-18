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
// Arguments: write_firrtl_error.hlc
// Source: tests/YosysTests/backends/write_firrtl_error/top1.v
// Source: tests/YosysTests/backends/write_firrtl_error/top2.v
// Source: tests/YosysTests/backends/write_firrtl_error/top3.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class WriteFirrtlErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_firrtl_error.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WriteFirrtlErrorTest, ReportsCompMultiplyDefinedDesignUnit) {
  // write_firrtl_error/top1.v:1: module top
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at write_firrtl_error/top1.v:1";
  // write_firrtl_error/top2.v:1: module top
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at write_firrtl_error/top2.v:1";
  // write_firrtl_error/top3.v:1: module top
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at write_firrtl_error/top3.v:1";
}

TEST_F(WriteFirrtlErrorTest, ReportsIllegalWireLhs) {
  // write_firrtl_error/top2.v:12: q_a <= 8'h00;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q_a"), 12, 9), nullptr)
      << "q_a at write_firrtl_error/top2.v:12";
  // write_firrtl_error/top2.v:13: q_b <= 8'd0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q_b"), 13, 9), nullptr)
      << "q_b at write_firrtl_error/top2.v:13";
  // write_firrtl_error/top2.v:26: q_a <= data_a;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q_a"), 26, 4), nullptr)
      << "q_a at write_firrtl_error/top2.v:26";
  // write_firrtl_error/top2.v:30: q_a <= ram[addr_a];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q_a"), 30, 4), nullptr)
      << "q_a at write_firrtl_error/top2.v:30";
  // write_firrtl_error/top2.v:44: q_b <= data_b;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q_b"), 44, 4), nullptr)
      << "q_b at write_firrtl_error/top2.v:44";
  // write_firrtl_error/top2.v:48: q_b <= ram[addr_b];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q_b"), 48, 4), nullptr)
      << "q_b at write_firrtl_error/top2.v:48";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
