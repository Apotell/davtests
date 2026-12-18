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
// Arguments: write_firrtl_shift.hlc
// Source: tests/YosysTests/backends/write_firrtl_shift/top_clean.v
// Source: tests/YosysTests/backends/write_firrtl_shift/testbench.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class WriteFirrtlShiftTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_firrtl_shift.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WriteFirrtlShiftTest, ReportsCompMultiplyDefinedDesignUnit) {
  // write_firrtl_shift/top_clean.v:1: module top
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at write_firrtl_shift/top_clean.v:1";
}

TEST_F(WriteFirrtlShiftTest, ReportsSignedUnsignedPortConn) {
  // write_firrtl_shift/testbench.v:25: .A(out),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("out"), 25, 2), nullptr)
      << "out at write_firrtl_shift/testbench.v:25";
  // write_firrtl_shift/testbench.v:26: .cout(carryout)
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("carryout"), 26, 2), nullptr)
      << "carryout at write_firrtl_shift/testbench.v:26";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
