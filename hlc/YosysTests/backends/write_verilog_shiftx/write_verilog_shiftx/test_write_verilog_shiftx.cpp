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
// Arguments: write_verilog_shiftx.hlc
// Source: tests/YosysTests/backends/write_verilog_shiftx/top_clean.v
// Source: tests/YosysTests/backends/write_verilog_shiftx/testbench.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class WriteVerilogShiftxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_verilog_shiftx.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WriteVerilogShiftxTest, ReportsCompMultiplyDefinedDesignUnit) {
  // write_verilog_shiftx/top_clean.v:4: module top(a, y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 4, 1), nullptr)
      << "top at write_verilog_shiftx/top_clean.v:4";
}

TEST_F(WriteVerilogShiftxTest, ReportsSignedUnsignedPortConn) {
  // write_verilog_shiftx/testbench.v:19: .a(in),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("in"), 19, 2), nullptr)
      << "in at write_verilog_shiftx/testbench.v:19";
  // write_verilog_shiftx/testbench.v:20: .y(out)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("out"), 20, 2), nullptr)
      << "out at write_verilog_shiftx/testbench.v:20";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
