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
// Arguments: UhdmCoverage.hlc
// Source: tests/UhdmCoverage/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UhdmCoverageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UhdmCoverage.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UhdmCoverageTest, ReportsCompUndefinedVariable) {
  // line 6: ,parameter bit [1:0][dirs_lp-1:0][dirs_lp-1:0] routing_matrix_p = (dims_p == 2) ? StrictXY : StrictX
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("dirs_lp"), 6, 25), nullptr)
      << "dirs_lp at line 6";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("dirs_lp"), 6, 38), nullptr)
      << "dirs_lp at line 6";
  // line 36: .cord_dims_p(cord_dims_p)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cord_dims_p"), 36, 26), nullptr)
      << "cord_dims_p at line 36";
  // line 38: ,.cord_markers_pos_p(cord_markers_pos_p)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("cord_markers_pos_p"), 38, 34), nullptr)
      << "cord_markers_pos_p at line 38";
  // line 41: ,.routing_matrix_p(routing_matrix_p)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("routing_matrix_p"), 41, 32), nullptr)
      << "routing_matrix_p at line 41";
  // line 127: if ((i == 2'b10) || (i == 2'b11))
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 127, 18), nullptr) << "i at line 127";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 127, 34), nullptr) << "i at line 127";
  // line 130: ? atomic_result[0+:slice_width_lp]
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("atomic_result"), 130, 20), nullptr)
      << "atomic_result at line 130";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("slice_width_lp"), 130, 37), nullptr)
      << "slice_width_lp at line 130";
  // line 131: : st_data_tv_r[0+:slice_width_lp];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("st_data_tv_r"), 131, 20), nullptr)
      << "st_data_tv_r at line 131";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("slice_width_lp"), 131, 36), nullptr)
      << "slice_width_lp at line 131";
  // line 135: assign slice_data = st_data_tv_r[0+:slice_width_lp];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("st_data_tv_r"), 135, 37), nullptr)
      << "st_data_tv_r at line 135";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("slice_width_lp"), 135, 53), nullptr)
      << "slice_width_lp at line 135";
  // line 138: if (mc_y_dim_p > 0)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("mc_y_dim_p"), 138, 19), nullptr)
      << "mc_y_dim_p at line 138";
  // line 141: #(.bp_params_p(bp_params_p))
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_params_p"), 141, 40), nullptr)
      << "bp_params_p at line 141";
  // line 149: assign lce_req_link_lo[i] = '0;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("lce_req_link_lo"), 149, 26), nullptr)
      << "lce_req_link_lo at line 149";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 149, 42), nullptr) << "i at line 149";
  // line 150: assign lce_cmd_link_lo[i] = '0;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("lce_cmd_link_lo"), 150, 27), nullptr)
      << "lce_cmd_link_lo at line 150";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 150, 43), nullptr) << "i at line 150";
}

TEST_F(UhdmCoverageTest, ReportsUnsupportedTypespec) {
  // line 27: M m1();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M"), 27, 9), nullptr) << "M at line 27";
  // line 75: U1 u1();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("U1"), 75, 1), nullptr) << "U1 at line 75";
  // line 140: bp_l2e_tile_node
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_l2e_tile_node"), 140, 24), nullptr)
      << "bp_l2e_tile_node at line 140";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
