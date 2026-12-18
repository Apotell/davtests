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
// Arguments: read_verilog_real_value_shift_concat.hlc
// Source: tests/YosysTests/frontends/read_verilog_real_value_shift_concat/top1.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ReadVerilogRealValueShiftConcatTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_verilog_real_value_shift_concat.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ReadVerilogRealValueShiftConcatTest, ReportsCompMultiplyDefinedDesignUnit) {
  // line 1: module mux2 (S,A,B,Y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("mux2"), 1, 1), nullptr)
      << "mux2 at line 1";
  // line 9: module mux4 ( S, D, Y );
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("mux4"), 9, 1), nullptr)
      << "mux4 at line 9";
  // line 31: module mux8 ( S, D, Y );
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("mux8"), 31, 1), nullptr)
      << "mux8 at line 31";
  // line 57: module mux16 (D, S, Y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("mux16"), 57, 1), nullptr)
      << "mux16 at line 57";
  // line 67: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 67, 1), nullptr)
      << "top at line 67";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
