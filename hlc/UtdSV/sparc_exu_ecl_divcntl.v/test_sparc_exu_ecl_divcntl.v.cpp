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
// Arguments: sparc_exu_ecl_divcntl.v.hlc
// Source: tests/UtdSV/sparc_exu_ecl_divcntl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcExuEclDivcntlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_exu_ecl_divcntl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcExuEclDivcntlVTest, ReportsUnsupportedTypespec) {
  // line 180: dff_s #(6) divstate_dff(.din(next_state[5:0]), .clk(clk), .q(div_state[5:0]), .se(se), .si(),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 180, 4), nullptr)
      << "dff_s at line 180";
  // line 217: sparc_exu_ecl_cnt6 cnt6(.reset (reset_cnt),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("sparc_exu_ecl_cnt6"), 217, 4), nullptr)
      << "sparc_exu_ecl_cnt6 at line 217";
  // line 253: mux2ds #(2) qnext_mux(.dout(q_next_nocout[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 253, 4), nullptr)
      << "mux2ds at line 253";
  // line 258: dp_mux2es qnext_cout_mux(.dout(q_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_mux2es"), 258, 4), nullptr)
      << "dp_mux2es at line 258";
  // line 263: dff_s q_dff(.din(q_next), .clk(clk), .q(ecl_div_newq), .se(se), .si(),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 263, 4), nullptr)
      << "dff_s at line 263";
  // line 280: mux2ds #(2) subnext_mux(.dout(sub_next_nocout[1:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 280, 4), nullptr)
      << "mux2ds at line 280";
  // line 285: dp_mux2es subtract_cout_mux(.dout(sub_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_mux2es"), 285, 4), nullptr)
      << "dp_mux2es at line 285";
  // line 290: dff_s sub_dff(.din(sub_next), .clk(clk), .q(subtract), .se(se), .si(),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 290, 4), nullptr)
      << "dff_s at line 290";
  // line 315: dff_s zero_rem_dff(.din(zero_rem_d), .clk(clk), .q(zero_rem_q),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 315, 4), nullptr)
      << "dff_s at line 315";
  // line 331: dff_s last_cin_dff(.din(last_cin_next), .clk(clk), .q(last_cin),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 331, 4), nullptr)
      << "dff_s at line 331";
  // line 346: dffe_s inputs_neg_dff(.din(inputs_neg_d), .clk(clk), .q(inputs_neg_q),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 346, 4), nullptr)
      << "dffe_s at line 346";
  // line 348: dff_s #(5) cc_sig_dff(.din({div_ecl_upper32_equal, div_ecl_gencc_in_msb_l,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 348, 4), nullptr)
      << "dff_s at line 348";
  // line 379: dff_s #(3) muls_overlow_dff(.din({muls_rs1_data_31_m, rs2_data_31_m, div_ecl_adder_out_31}),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 379, 4), nullptr)
      << "dff_s at line 379";
  // line 385: dff_s muls_c_dff(.din(next_muls_c), .clk(clk), .q(muls_c),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 385, 4), nullptr)
      << "dff_s at line 385";
  // line 387: dff_s muls_v_dff(.din(next_muls_v), .clk(clk), .q(muls_v),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 387, 4), nullptr)
      << "dff_s at line 387";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
