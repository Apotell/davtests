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
// Arguments: YosysOldSasc.hlc
// Source: tests/YosysOldTests/sasc/rtl/sasc_fifo4.v
// Source: tests/YosysOldTests/sasc/rtl/sasc_top.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysOldSascTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysOldSasc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysOldSascTest, ReportsCompMultiplyDefinedDesignUnit) {
  // rtl/sasc_fifo4.v:63: module sasc_fifo4(clk, rst, clr, din, we, dout, re, full, empty);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("sasc_fifo4"), 63, 1), nullptr)
      << "sasc_fifo4 at rtl/sasc_fifo4.v:63";
  // rtl/sasc_top.v:73: module sasc_top( clk, rst,
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("sasc_top"), 73, 1), nullptr)
      << "sasc_top at rtl/sasc_top.v:73";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
