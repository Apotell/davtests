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
// Arguments: Bindings.hlc
// Source: tests/Bindings/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BindingsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Bindings.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BindingsTest, ReportsCompUndefinedVariable) {
  // line 60: assign next_lfsr_state = LfsrDw'(entropy_i) ^ ({LfsrDw{lfsr_q[0]}} & coeffs) ^ (lfsr_q >> 1);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("entropy_i"), 60, 36), nullptr)
      << "entropy_i at line 60";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("lfsr_q"), 60, 58), nullptr)
      << "lfsr_q at line 60";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("coeffs"), 60, 72), nullptr)
      << "coeffs at line 60";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("lfsr_q"), 60, 83), nullptr)
      << "lfsr_q at line 60";
  // line 62: assign lockup = ~(|lfsr_q);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("lfsr_q"), 62, 21), nullptr)
      << "lfsr_q at line 62";
  // line 72: always @(posedge clk_i)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk_i"), 72, 21), nullptr)
      << "clk_i at line 72";
  // line 74: if (reset_i)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("reset_i"), 74, 13), nullptr)
      << "reset_i at line 74";
  // line 75: data_r <= (width_p) ' (reset_val_p);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("data_r"), 75, 11), nullptr)
      << "data_r at line 75";
  // line 77: data_r <= data_i;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("data_r"), 77, 11), nullptr)
      << "data_r at line 77";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("data_i"), 77, 21), nullptr)
      << "data_i at line 77";
  // line 96: wire [width_p-1:0] shifted = width_p ' ({fill, t[j]} >> (1 << j));
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("fill"), 96, 45), nullptr)
      << "fill at line 96";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("t"), 96, 51), nullptr) << "t at line 96";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 96, 53), nullptr) << "j at line 96";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("j"), 96, 66), nullptr) << "j at line 96";
  // line 97: if (GEN) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("GEN"), 97, 8), nullptr) << "GEN at line 97";
  // line 101: unique casez({last_r, reqs_i})
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("last_r"), 101, 19), nullptr)
      << "last_r at line 101";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("reqs_i"), 101, 27), nullptr)
      << "reqs_i at line 101";
  // line 102: 2'b?_0: begin sel_one_hot_n = 1'b0; tag_o = (lg_inputs_p) ' (0); end // X
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sel_one_hot_n"), 102, 19), nullptr)
      << "sel_one_hot_n at line 102";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("tag_o"), 102, 41), nullptr)
      << "tag_o at line 102";
  // line 103: 2'b0_1: begin sel_one_hot_n= 1'b1; tag_o = (lg_inputs_p) ' (0); end
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sel_one_hot_n"), 103, 19), nullptr)
      << "sel_one_hot_n at line 103";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("tag_o"), 103, 40), nullptr)
      << "tag_o at line 103";
  // line 104: default: begin sel_one_hot_n= {1{1'bx}}; tag_o = (lg_inputs_p) ' (0); end // X
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sel_one_hot_n"), 104, 22), nullptr)
      << "sel_one_hot_n at line 104";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("tag_o"), 104, 48), nullptr)
      << "tag_o at line 104";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
