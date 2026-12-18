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
// Arguments: YosysDsp.hlc
// Source: tests/YosysDsp/fastfir_fixedtaps.v
// Source: tests/YosysDsp/slowfil_fixedtaps.v
// Source: tests/YosysDsp/fastfir_dynamictaps.v
// Source: tests/YosysDsp/slowfil_srl.vh
// Source: tests/YosysDsp/smplfir.v
//
// PpCannotOpenIncludeFile: the file named by `include is found neither relative to the including file
// nor in the include directories given on the command line (Sec 22.4).
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysDspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysDsp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysDspTest, ReportsPpCannotOpenIncludeFile) {
  // fastfir_fixedtaps.v:20: `include "fastfir.vh"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("fastfir.vh"), 20, 1), nullptr)
      << "fastfir.vh at fastfir_fixedtaps.v:20";
  // fastfir_fixedtaps.v:21: `include "firtap.vh"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("firtap.vh"), 21, 1), nullptr)
      << "firtap.vh at fastfir_fixedtaps.v:21";
  // slowfil_fixedtaps.v:21: `include "slowfil.vh"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("slowfil.vh"), 21, 1), nullptr)
      << "slowfil.vh at slowfil_fixedtaps.v:21";
  // fastfir_dynamictaps.v:20: `include "fastfir.vh"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("fastfir.vh"), 20, 1), nullptr)
      << "fastfir.vh at fastfir_dynamictaps.v:20";
  // fastfir_dynamictaps.v:21: `include "firtap.vh"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("firtap.vh"), 21, 1), nullptr)
      << "firtap.vh at fastfir_dynamictaps.v:21";
}

TEST_F(YosysDspTest, ReportsCompMultiplyDefinedDesignUnit) {
  // slowfil_srl.vh:49: module slowfil_srl(i_clk, i_reset, i_tap_wr, i_tap, i_ce, i_sample, o_ce, o_result);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("slowfil_srl"), 49, 1), nullptr)
      << "slowfil_srl at slowfil_srl.vh:49";
}

TEST_F(YosysDspTest, ReportsIllegalWireLhs) {
  // smplfir.v:63: o_val <= i_val + delayed;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_val"), 63, 4), nullptr) << "o_val at smplfir.v:63";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
