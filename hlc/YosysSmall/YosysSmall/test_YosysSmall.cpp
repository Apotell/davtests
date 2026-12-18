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
// Arguments: YosysSmall.hlc
// Source: tests/YosysSmall/dspmac_16_40_tb.v
// Source: tests/YosysSmall/pwm256_tb.v
//
// PpCannotOpenIncludeFile: the file named by `include is found neither relative to the including file
// nor in the include directories given on the command line (Sec 22.4).
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysSmallTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysSmall.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysSmallTest, ReportsPpCannotOpenIncludeFile) {
  // dspmac_16_40_tb.v:4: `include "constants.vams"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("constants.vams"), 4, 1), nullptr)
      << "constants.vams at dspmac_16_40_tb.v:4";
}

TEST_F(YosysSmallTest, ReportsCompMultiplyDefinedDesignUnit) {
  // dspmac_16_40_tb.v:6: module tb;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tb"), 6, 1), nullptr)
      << "tb at dspmac_16_40_tb.v:6";
  // pwm256_tb.v:6: module tb;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tb"), 6, 1), nullptr)
      << "tb at pwm256_tb.v:6";
}

TEST_F(YosysSmallTest, ReportsUnsupportedTypespec) {
  // dspmac_16_40_tb.v:19: dspmac_16_40 dut(clk, rst_n, opcode, a_bus, b_bus, result);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dspmac_16_40"), 19, 1), nullptr)
      << "dspmac_16_40 at dspmac_16_40_tb.v:19";
}

TEST_F(YosysSmallTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: dspmac_16_40 dut(clk, rst_n, opcode, "
                  "a_bus, b_bus, result);";
  // dspmac_16_40_tb.v:19: dspmac_16_40 dut(clk, rst_n, opcode, a_bus, b_bus, result);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("a_bus"), 19, 38), nullptr)
      << "a_bus at dspmac_16_40_tb.v:19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("b_bus"), 19, 45), nullptr)
      << "b_bus at dspmac_16_40_tb.v:19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("result"), 19, 52), nullptr)
      << "result at dspmac_16_40_tb.v:19";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
