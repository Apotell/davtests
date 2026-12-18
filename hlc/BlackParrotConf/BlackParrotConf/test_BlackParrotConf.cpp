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
// Arguments: BlackParrotConf.hlc
// Source: tests/BlackParrotConf/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BlackParrotConfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BlackParrotConf.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BlackParrotConfTest, ReportsUnsupportedTypespec) {
  // line 5614: bp_bedrock_msg_size_e msg_size;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_size_e"), 5614, 3), nullptr)
      << "bp_bedrock_msg_size_e at line 5614";
  // line 5622: bp_bedrock_cmd_type_e lce_cmd;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_cmd_type_e"), 5622, 3), nullptr)
      << "bp_bedrock_cmd_type_e at line 5622";
  // line 5624: bp_bedrock_mem_type_e mem_cmd;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_mem_type_e"), 5624, 3), nullptr)
      << "bp_bedrock_mem_type_e at line 5624";
  // line 5500: bp_bedrock_cmd_type_e lce_cmd;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_cmd_type_e"), 5500, 5), nullptr)
      << "bp_bedrock_cmd_type_e at line 5500";
  // line 5501: bp_bedrock_mem_type_e mem_cmd;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_mem_type_e"), 5501, 5), nullptr)
      << "bp_bedrock_mem_type_e at line 5501";
  // line 5944: bp_bedrock_req_non_excl_e non_exclusive;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_req_non_excl_e"), 5944, 5), nullptr)
      << "bp_bedrock_req_non_excl_e at line 5944";
  // line 5970: bp_bedrock_msg_size_e size;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_size_e"), 5970, 5), nullptr)
      << "bp_bedrock_msg_size_e at line 5970";
  // line 5972: bp_bedrock_msg_u msg_type;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_u"), 5972, 5), nullptr)
      << "bp_bedrock_msg_u at line 5972";
  // line 5985: bp_bedrock_msg_size_e size;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_size_e"), 5985, 5), nullptr)
      << "bp_bedrock_msg_size_e at line 5985";
  // line 5987: bp_bedrock_msg_u msg_type;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_u"), 5987, 5), nullptr)
      << "bp_bedrock_msg_u at line 5987";
  // line 6000: bp_bedrock_msg_size_e size;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_size_e"), 6000, 5), nullptr)
      << "bp_bedrock_msg_size_e at line 6000";
  // line 6002: bp_bedrock_msg_u msg_type;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_bedrock_msg_u"), 6002, 5), nullptr)
      << "bp_bedrock_msg_u at line 6002";
  // line 5680: #(parameter bp_params_e bp_params_p = e_bp_unicore_half_cfg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_params_e"), 5680, 15), nullptr)
      << "bp_params_e at line 5680";
  // line 6092: #(parameter bp_params_e bp_params_p = e_bp_default_cfg // Replaced by the flow with a specific bp_cfg
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_params_e"), 6092, 14), nullptr)
      << "bp_params_e at line 6092";
  // line 6442: bp_me_nonsynth_cce_tracer
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_me_nonsynth_cce_tracer"), 6442, 9), nullptr)
      << "bp_me_nonsynth_cce_tracer at line 6442";
}

TEST_F(BlackParrotConfTest, ReportsCompUndefinedVariable) {
  // line 5661: localparam mem_cmd_payload_mask_gp = (1 << e_bedrock_mem_uc_wr) | (1 << e_bedrock_mem_wr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("e_bedrock_mem_uc_wr"), 5661, 47), nullptr)
      << "e_bedrock_mem_uc_wr at line 5661";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("e_bedrock_mem_wr"), 5661, 76), nullptr)
      << "e_bedrock_mem_wr at line 5661";
  // line 5662: localparam mem_resp_payload_mask_gp = (1 << e_bedrock_mem_uc_rd) | (1 << e_bedrock_mem_rd);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("e_bedrock_mem_uc_rd"), 5662, 47), nullptr)
      << "e_bedrock_mem_uc_rd at line 5662";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("e_bedrock_mem_rd"), 5662, 76), nullptr)
      << "e_bedrock_mem_rd at line 5662";
  // line 5866: (cce_id_width_p+lce_id_width_p+$bits(bp_bedrock_req_non_excl_e)+( ((lce_assoc_p)==1) ? 1 :
  // $clog2((lce_assoc_p))))
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_req_non_excl_e"), 5866, 40),
            nullptr)
      << "bp_bedrock_req_non_excl_e at line 5866";
  // line 5877: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+lce_req_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 5877, 10), nullptr)
      << "bp_bedrock_msg_u at line 5877";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 5877, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 5877";
  // line 5882: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+lce_cmd_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 5882, 10), nullptr)
      << "bp_bedrock_msg_u at line 5882";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 5882, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 5882";
  // line 5887: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+lce_resp_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 5887, 10), nullptr)
      << "bp_bedrock_msg_u at line 5887";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 5887, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 5887";
  // line 5893: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+lce_req_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 5893, 10), nullptr)
      << "bp_bedrock_msg_u at line 5893";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 5893, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 5893";
  // line 5900: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+lce_cmd_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 5900, 10), nullptr)
      << "bp_bedrock_msg_u at line 5900";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 5900, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 5900";
  // line 5907: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+lce_resp_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 5907, 10), nullptr)
      << "bp_bedrock_msg_u at line 5907";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 5907, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 5907";
  // line 6092: #(parameter bp_params_e bp_params_p = e_bp_default_cfg // Replaced by the flow with a specific bp_cfg
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("e_bp_default_cfg"), 6092, 40), nullptr)
      << "e_bp_default_cfg at line 6092";
  // line 6392: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+cce_mem_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 6392, 10), nullptr)
      << "bp_bedrock_msg_u at line 6392";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 6392, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 6392";
  // line 6398: ($bits(bp_bedrock_msg_u)+paddr_width_p+$bits(bp_bedrock_msg_size_e)+cce_mem_payload_width_lp)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_u"), 6398, 10), nullptr)
      << "bp_bedrock_msg_u at line 6398";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bp_bedrock_msg_size_e"), 6398, 48), nullptr)
      << "bp_bedrock_msg_size_e at line 6398";
  // line 6478: ,.sets_p(sets_p)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sets_p"), 6478, 22), nullptr)
      << "sets_p at line 6478";
  // line 6479: ,.assoc_p(assoc_p)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("assoc_p"), 6479, 23), nullptr)
      << "assoc_p at line 6479";
  // line 6480: ,.block_width_p(block_width_p)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("block_width_p"), 6480, 29), nullptr)
      << "block_width_p at line 6480";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
