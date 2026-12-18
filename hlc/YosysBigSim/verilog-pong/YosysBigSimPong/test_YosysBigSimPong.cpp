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
// Arguments: YosysBigSimPong.hlc
// Source: tests/YosysBigSim/verilog-pong/sim/bench.v
// Source: tests/YosysBigSim/verilog-pong/rtl/front_rom.v
//
// PpUndefUnkownMacro: an attempt to undefine a text macro that was not defined can issue a warning
// (Sec 22.5.2).
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysBigSimPongTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysBigSimPong.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysBigSimPongTest, ReportsPpUndefUnkownMacro) {
  // sim/bench.v:5: `undef WRITE_FRAMES_PPM
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("WRITE_FRAMES_PPM"), 5, 8), nullptr)
      << "WRITE_FRAMES_PPM at sim/bench.v:5";
}

TEST_F(YosysBigSimPongTest, ReportsCompMultiplyDefinedDesignUnit) {
  // rtl/front_rom.v:1: module font_rom
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("font_rom"), 1, 1), nullptr)
      << "font_rom at rtl/front_rom.v:1";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
