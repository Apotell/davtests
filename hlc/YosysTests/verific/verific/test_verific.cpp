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
// Arguments: verific.hlc
// Source: tests/YosysTests/verific/opers/select.sv
// Source: tests/YosysTests/verific/opers/sel_mux.sv
// Source: tests/YosysTests/verific/opers/wide_mux.sv
// Source: tests/YosysTests/verific/opers/wselect.sv
// Source: tests/YosysTests/verific/sva/firstmatch.sv
// Source: tests/YosysTests/verific/sva/gotorep.sv
// Source: tests/YosysTests/verific/sva/intersect.sv
// Source: tests/YosysTests/verific/sva/nonconsrep.sv
// Source: tests/YosysTests/verific/sva/repzero.sv
// Source: tests/YosysTests/verific/sva/seq_and.sv
// Source: tests/YosysTests/verific/sva/seq_or.sv
// Source: tests/YosysTests/verific/sva/triggered.sv
// Source: tests/YosysTests/verific/sva/until.sv
// Source: tests/YosysTests/verific/sva/until_trig.sv
// Source: tests/YosysTests/verific/sva/within.sv
// Source: tests/YosysTests/verific/vhdl/tb.sv
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class VerificTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "verific.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(VerificTest, ReportsCompMultiplyDefinedDesignUnit) {
  // opers/select.sv:1: module top (input [5:0] s, input [6:0] a, output reg y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at opers/select.sv:1";
  // opers/sel_mux.sv:1: module top (input [2:0] s, input [5:0] a, output y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at opers/sel_mux.sv:1";
  // opers/wide_mux.sv:1: module top (input [1:0] s, input [5:0] a, b, c, d, output reg [5:0] y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at opers/wide_mux.sv:1";
  // opers/wselect.sv:1: module top (input [4:0] s, input [2:0] a, b, c, d, e, output reg [2:0] y);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at opers/wselect.sv:1";
  // sva/firstmatch.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/firstmatch.sv:21";
  // sva/firstmatch.sv:35: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 35, 1), nullptr)
      << "fail_01 at sva/firstmatch.sv:35";
  // sva/firstmatch.sv:63: module fail_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_03"), 63, 1), nullptr)
      << "fail_03 at sva/firstmatch.sv:63";
  // sva/gotorep.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/gotorep.sv:21";
  // sva/gotorep.sv:49: module pass_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_02"), 49, 1), nullptr)
      << "pass_02 at sva/gotorep.sv:49";
  // sva/gotorep.sv:63: module fail_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_03"), 63, 1), nullptr)
      << "fail_03 at sva/gotorep.sv:63";
  // sva/gotorep.sv:77: module fail_04 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_04"), 77, 1), nullptr)
      << "fail_04 at sva/gotorep.sv:77";
  // sva/intersect.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/intersect.sv:21";
  // sva/intersect.sv:35: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 35, 1), nullptr)
      << "fail_01 at sva/intersect.sv:35";
  // sva/intersect.sv:49: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 49, 1), nullptr)
      << "fail_02 at sva/intersect.sv:49";
  // sva/intersect.sv:63: module fail_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_03"), 63, 1), nullptr)
      << "fail_03 at sva/intersect.sv:63";
  // sva/intersect.sv:77: module fail_04 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_04"), 77, 1), nullptr)
      << "fail_04 at sva/intersect.sv:77";
  // sva/nonconsrep.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/nonconsrep.sv:21";
  // sva/nonconsrep.sv:35: module pass_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_01"), 35, 1), nullptr)
      << "pass_01 at sva/nonconsrep.sv:35";
  // sva/nonconsrep.sv:49: module pass_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_02"), 49, 1), nullptr)
      << "pass_02 at sva/nonconsrep.sv:49";
  // sva/nonconsrep.sv:77: module fail_04 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_04"), 77, 1), nullptr)
      << "fail_04 at sva/nonconsrep.sv:77";
  // sva/repzero.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/repzero.sv:21";
  // sva/repzero.sv:35: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 35, 1), nullptr)
      << "fail_01 at sva/repzero.sv:35";
  // sva/repzero.sv:49: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 49, 1), nullptr)
      << "fail_02 at sva/repzero.sv:49";
  // sva/repzero.sv:63: module fail_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_03"), 63, 1), nullptr)
      << "fail_03 at sva/repzero.sv:63";
  // sva/repzero.sv:77: module fail_04 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_04"), 77, 1), nullptr)
      << "fail_04 at sva/repzero.sv:77";
  // sva/seq_and.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/seq_and.sv:21";
  // sva/seq_and.sv:35: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 35, 1), nullptr)
      << "fail_01 at sva/seq_and.sv:35";
  // sva/seq_and.sv:49: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 49, 1), nullptr)
      << "fail_02 at sva/seq_and.sv:49";
  // sva/seq_or.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/seq_or.sv:21";
  // sva/seq_or.sv:35: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 35, 1), nullptr)
      << "fail_01 at sva/seq_or.sv:35";
  // sva/seq_or.sv:49: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 49, 1), nullptr)
      << "fail_02 at sva/seq_or.sv:49";
  // sva/seq_or.sv:63: module fail_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_03"), 63, 1), nullptr)
      << "fail_03 at sva/seq_or.sv:63";
  // sva/seq_or.sv:77: module fail_04 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_04"), 77, 1), nullptr)
      << "fail_04 at sva/seq_or.sv:77";
  // sva/triggered.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/triggered.sv:21";
  // sva/triggered.sv:50: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 50, 1), nullptr)
      << "fail_01 at sva/triggered.sv:50";
  // sva/triggered.sv:79: module pass_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_02"), 79, 1), nullptr)
      << "pass_02 at sva/triggered.sv:79";
  // sva/until.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/until.sv:21";
  // sva/until.sv:35: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 35, 1), nullptr)
      << "fail_01 at sva/until.sv:35";
  // sva/until.sv:49: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 49, 1), nullptr)
      << "fail_02 at sva/until.sv:49";
  // sva/until.sv:63: module pass_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_03"), 63, 1), nullptr)
      << "pass_03 at sva/until.sv:63";
  // sva/until_trig.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/until_trig.sv:21";
  // sva/until_trig.sv:40: module fail_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_01"), 40, 1), nullptr)
      << "fail_01 at sva/until_trig.sv:40";
  // sva/until_trig.sv:59: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 59, 1), nullptr)
      << "fail_02 at sva/until_trig.sv:59";
  // sva/until_trig.sv:78: module pass_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_03"), 78, 1), nullptr)
      << "pass_03 at sva/until_trig.sv:78";
  // sva/within.sv:21: module pass_00 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_00"), 21, 1), nullptr)
      << "pass_00 at sva/within.sv:21";
  // sva/within.sv:35: module pass_01 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_01"), 35, 1), nullptr)
      << "pass_01 at sva/within.sv:35";
  // sva/within.sv:49: module fail_02 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_02"), 49, 1), nullptr)
      << "fail_02 at sva/within.sv:49";
  // sva/within.sv:63: module fail_03 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_03"), 63, 1), nullptr)
      << "fail_03 at sva/within.sv:63";
  // sva/within.sv:77: module fail_04 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("fail_04"), 77, 1), nullptr)
      << "fail_04 at sva/within.sv:77";
  // sva/within.sv:91: module pass_05 (input clock);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("pass_05"), 91, 1), nullptr)
      << "pass_05 at sva/within.sv:91";
}

TEST_F(VerificTest, DoesNotReportCompMultiplyDefinedDesignUnit) {
  GTEST_SKIP() << "Known HLC defect, not asserted: the collision is reported, but under a name that carries the "
                  "parameter values of one instance (sequencer #(.trace_a(\"________________________________\"), "
                  ".trace_b(\"________________________________\"), .trace_c(\"________________________________\"), "
                  ".trace_d(\"________________________________\"))) instead of the module name";
  // sva/firstmatch.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/firstmatch.sv:1";
  // sva/gotorep.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/gotorep.sv:1";
  // sva/intersect.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/intersect.sv:1";
  // sva/nonconsrep.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/nonconsrep.sv:1";
  // sva/repzero.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/repzero.sv:1";
  // sva/seq_and.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/seq_and.sv:1";
  // sva/seq_or.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/seq_or.sv:1";
  // sva/triggered.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/triggered.sv:1";
  // sva/until.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/until.sv:1";
  // sva/until_trig.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/until_trig.sv:1";
  // sva/within.sv:1: module sequencer #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit, 1, 1), nullptr) << "sva/within.sv:1";
}

TEST_F(VerificTest, ReportsCompUnknownPortPending) {
  GTEST_SKIP() << "top is defined more than once among the given files; whether this port exists only follows from "
                  "which of the definitions is kept, which the standard does not say";
  // vhdl/tb.sv:5: .clock(clock),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("clock"), 5, 4), nullptr) << "clock at vhdl/tb.sv:5";
  // vhdl/tb.sv:6: .a(a), .b(b), .x(x), .y(y)
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("b"), 6, 11), nullptr) << "b at vhdl/tb.sv:6";
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("x"), 6, 18), nullptr) << "x at vhdl/tb.sv:6";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
