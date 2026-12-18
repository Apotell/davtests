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
// Arguments: SimpleParserTest.hlc
// Source: tests/SimpleParserTest/lfsr_task.v
// Source: tests/SimpleParserTest/arbiter.inc
// Source: tests/SimpleParserTest/encoder_case.v
// Source: tests/SimpleParserTest/m_input_mult.v
// Source: tests/SimpleParserTest/synfifo.v
// Source: tests/SimpleParserTest/arbiter_tb.v
//
// CompUndeclaredPort: each port named in a non-ANSI port list shall also be declared in the module body
// as input, output, inout, ref or an interface port (Sec 23.2.2.1).
// CompMultiplyDefinedDesignUnit: module names share the definitions name space (Sec 3.13), so a second
// module with the same name collides with the first.
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1); an output port
// without a port kind is a net (Sec 23.2.2.3).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SimpleParserTestTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleParserTest.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SimpleParserTestTest, ReportsCompUndeclaredPort) {
  // lfsr_task.v:2: module LFSR_TASK (clock, Reset, seed1, seed2, random1, random2);
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("Reset"), 2, 26), nullptr)
      << "Reset at lfsr_task.v:2";
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("seed2"), 2, 40), nullptr)
      << "seed2 at lfsr_task.v:2";
}

TEST_F(SimpleParserTestTest, ReportsCompMultiplyDefinedDesignUnit) {
  // arbiter.inc:6: module arbiter (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("arbiter"), 6, 1), nullptr)
      << "arbiter at arbiter.inc:6";
  // encoder_case.v:8: module encoder_using_case(
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("encoder_using_case"), 8, 1), nullptr)
      << "encoder_using_case at encoder_case.v:8";
}

TEST_F(SimpleParserTestTest, ReportsIllegalWireLhs) {
  // m_input_mult.v:8: 2'b000 : out2 = in1[0];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 8, 11), nullptr)
      << "out2 at m_input_mult.v:8";
  // m_input_mult.v:9: 2'b001 : out2 = in1[1];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 9, 11), nullptr)
      << "out2 at m_input_mult.v:9";
  // m_input_mult.v:10: 2'b010 : out2 = in1[2];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 10, 11), nullptr)
      << "out2 at m_input_mult.v:10";
  // m_input_mult.v:11: 2'b011 : out2 = in1[3];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 11, 11), nullptr)
      << "out2 at m_input_mult.v:11";
  // m_input_mult.v:12: 2'b100 : out2 = in1[4];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 12, 11), nullptr)
      << "out2 at m_input_mult.v:12";
  // m_input_mult.v:13: 2'b101 : out2 = in1[5];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 13, 11), nullptr)
      << "out2 at m_input_mult.v:13";
  // m_input_mult.v:14: 2'b110 : out2 = in1[6];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 14, 11), nullptr)
      << "out2 at m_input_mult.v:14";
  // m_input_mult.v:15: 2'b111 : out2 = in1[7];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out2"), 15, 11), nullptr)
      << "out2 at m_input_mult.v:15";
  // m_input_mult.v:57: Sel = 2'b11;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Sel"), 57, 2), nullptr)
      << "Sel at m_input_mult.v:57";
  // m_input_mult.v:58: B = 1'b1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("B"), 58, 2), nullptr) << "B at m_input_mult.v:58";
  // m_input_mult.v:61: Sel = 2'b01;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Sel"), 61, 2), nullptr)
      << "Sel at m_input_mult.v:61";
  // m_input_mult.v:62: B = 1'b1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("B"), 62, 2), nullptr) << "B at m_input_mult.v:62";
  // m_input_mult.v:65: Sel = 2'b10;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Sel"), 65, 2), nullptr)
      << "Sel at m_input_mult.v:65";
  // m_input_mult.v:66: B = 1'b1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("B"), 66, 2), nullptr) << "B at m_input_mult.v:66";
  // m_input_mult.v:69: Sel = 2'bxx;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Sel"), 69, 2), nullptr)
      << "Sel at m_input_mult.v:69";
  // m_input_mult.v:70: B = 1'bx;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("B"), 70, 2), nullptr) << "B at m_input_mult.v:70";
}

TEST_F(SimpleParserTestTest, ReportsUnsupportedTypespec) {
  // synfifo.v:91: ram_dp_ar_aw #(DATA_WIDTH,ADDR_WIDTH)DP_RAM (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ram_dp_ar_aw"), 91, 1), nullptr)
      << "ram_dp_ar_aw at synfifo.v:91";
}

TEST_F(SimpleParserTestTest, ReportsCompUndefinedVariable) {
  // lfsr_task.v:18: for (i=1; I<=7; i=I+1)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("I"), 18, 20), nullptr)
      << "I at lfsr_task.v:18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("I"), 18, 12), nullptr)
      << "I at lfsr_task.v:18";
}

TEST_F(SimpleParserTestTest, ReportsCompTooManyPortConnectionsPending) {
  GTEST_SKIP() << "arbiter is defined twice (another_arbiter.v and arbiter.inc); the port count error on instance U "
                  "only follows from which of the two definitions is kept, which the standard does not say";
  // arbiter_tb.v:58: gnt3,
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("U"), 58, 2), nullptr)
      << "U at arbiter_tb.v:58";
  // arbiter_tb.v:59: gnt2,
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("U"), 59, 2), nullptr)
      << "U at arbiter_tb.v:59";
  // arbiter_tb.v:60: gnt1,
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("U"), 60, 2), nullptr)
      << "U at arbiter_tb.v:60";
  // arbiter_tb.v:61: gnt0
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("U"), 61, 2), nullptr)
      << "U at arbiter_tb.v:61";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
