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
  // Sampled: 10 more reports of this diagnostic are not checked here.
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
  // Sampled: 20 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
