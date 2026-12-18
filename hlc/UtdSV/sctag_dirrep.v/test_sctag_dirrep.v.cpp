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
// Arguments: sctag_dirrep.v.hlc
// Source: tests/UtdSV/sctag_dirrep.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagDirrepVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_dirrep.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagDirrepVTest, ReportsUnsupportedTypespec) {
  // line 111: dffe_s #(1) ff_tagdp_lkup_addr11_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 111, 1), nullptr)
      << "dffe_s at line 111";
  // line 123: dff_s #(1) ff_dir_error_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 123, 1), nullptr)
      << "dff_s at line 123";
  // line 130: dff_s #(1) ff_wr_par_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 130, 1), nullptr)
      << "dff_s at line 130";
  // line 137: dff_s #(1) ff_dir_vld_dcd_c4_l
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 137, 1), nullptr)
      << "dff_s at line 137";
  // line 145: dff_s #(1) ff_dc_rd_en_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 145, 1), nullptr)
      << "dff_s at line 145";
  // line 152: dff_s #(1) ff_ic_rd_en_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 152, 1), nullptr)
      << "dff_s at line 152";
  // line 159: dff_s #(1) ff_dc_wr_en_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 159, 1), nullptr)
      << "dff_s at line 159";
  // line 166: dff_s #(1) ff_ic_wr_en_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 166, 1), nullptr)
      << "dff_s at line 166";
  // line 174: dff_s #(8) ff_inval_mask_dcd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 174, 1), nullptr)
      << "dff_s at line 174";
  // line 181: dff_s #(8) ff_inval_mask_icd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 181, 1), nullptr)
      << "dff_s at line 181";
  // line 198: dff_s #(4) ff_dir_panel_dcd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 198, 1), nullptr)
      << "dff_s at line 198";
  // line 220: dff_s #(4) ff_dir_panel_icd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 220, 1), nullptr)
      << "dff_s at line 220";
  // line 246: dff_s #(3) ff_lkup_row_addr_dcd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 246, 1), nullptr)
      << "dff_s at line 246";
  // line 259: dff_s #(4) ff_lkup_bank_ena_dcd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
  // line 267: dff_s #(3) ff_lkup_row_addr_icd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 267, 1), nullptr)
      << "dff_s at line 267";
  // line 282: dff_s #(4) ff_lkup_bank_ena_icd_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 282, 1), nullptr)
      << "dff_s at line 282";
  // line 297: dff_s #(6) ff_wr_dc_dir_entry_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 297, 1), nullptr)
      << "dff_s at line 297";
  // line 305: dff_s #(6) ff_wr_ic_dir_entry_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 305, 1), nullptr)
      << "dff_s at line 305";
  // line 317: dff_s #(1) ff_ic_dir_clear_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 317, 1), nullptr)
      << "dff_s at line 317";
  // line 325: dff_s #(1) ff_dc_dir_clear_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 325, 1), nullptr)
      << "dff_s at line 325";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
