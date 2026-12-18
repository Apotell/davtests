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
// Arguments: sctag_deccdp.v.hlc
// Source: tests/UtdSV/sctag_deccdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagDeccdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_deccdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagDeccdpVTest, ReportsUnsupportedTypespec) {
  // line 95: zzecc_sctag_ecc39 bit117_155
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 95, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 95";
  // line 104: dff_s #(32) ff_data_rtn_c8_127_96 // arrange this flop in 4 rows.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 104, 1), nullptr)
      << "dff_s at line 104";
  // line 111: zzecc_sctag_ecc39 bit78_116
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 111, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 111";
  // line 120: dff_s #(32) ff_data_rtn_c8_95_64 // arrange this flop in 4 rows.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 120, 1), nullptr)
      << "dff_s at line 120";
  // line 127: zzecc_sctag_ecc39 bit39_77
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 127, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 127";
  // line 136: dff_s #(32) ff_data_rtn_c8_63_32 // arrange this flop in 4 rows.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 136, 1), nullptr)
      << "dff_s at line 136";
  // line 143: zzecc_sctag_ecc39 bit0_38
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzecc_sctag_ecc39"), 143, 1), nullptr)
      << "zzecc_sctag_ecc39 at line 143";
  // line 152: dff_s #(32) ff_data_rtn_c8_31_0 // arrange this flop in 4 rows.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 152, 1), nullptr)
      << "dff_s at line 152";
  // line 169: dff_s #(28) ff_error_synd_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 169, 1), nullptr)
      << "dff_s at line 169";
  // line 176: dff_s #(28) ff_lda_syndrome_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 176, 1), nullptr)
      << "dff_s at line 176";
  // line 184: dff_s #(1) ff_dword_sel_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 184, 1), nullptr)
      << "dff_s at line 184";
  // line 191: mux2ds #(64) ret_mux
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 191, 1), nullptr)
      << "mux2ds at line 191";
  // line 201: mux2ds #(39) mux_left_diag_out
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 201, 1), nullptr)
      << "mux2ds at line 201";
  // line 210: mux2ds #(39) mux_rgt_diag_out
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 210, 1), nullptr)
      << "mux2ds at line 210";
  // line 216: mux2ds #(39) mux_diag_out
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 216, 1), nullptr)
      << "mux2ds at line 216";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
