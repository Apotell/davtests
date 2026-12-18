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
// Arguments: fpu_in_ctl.v.hlc
// Source: tests/UtdSV/fpu_in_ctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuInCtlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_in_ctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuInCtlVTest, ReportsUnsupportedTypespec) {
  // line 197: dffrl_async #(1) dffrl_in_ctl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 197, 1), nullptr)
      << "dffrl_async at line 197";
  // line 216: dffr_s #(1) i_fp_data_rdy (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 216, 1), nullptr)
      << "dffr_s at line 216";
  // line 228: dff_s #(1) i_fp_vld_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 228, 1), nullptr)
      << "dff_s at line 228";
  // line 239: dff_s #(5) i_fp_type_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 239, 1), nullptr)
      << "dff_s at line 239";
  // line 282: dffre_s #(4) i_inq_wrptr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 282, 1), nullptr)
      << "dffre_s at line 282";
  // line 299: dffre_s #(4) i_inq_div_wrptr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 299, 1), nullptr)
      << "dffre_s at line 299";
  // line 318: dff_s #(4) i_inq_wraddr_del (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 318, 1), nullptr)
      << "dff_s at line 318";
  // line 341: dff_s #(4) i_inq_rdptr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 341, 1), nullptr)
      << "dff_s at line 341";
  // line 361: dff_s #(4) i_inq_div_rdptr (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 361, 1), nullptr)
      << "dff_s at line 361";
  // line 374: dff_s #(1) i_inq_div_rd (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 374, 1), nullptr)
      << "dff_s at line 374";
  // line 391: dff_s #(4) i_inq_rdaddr_del (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 391, 1), nullptr)
      << "dff_s at line 391";
  // line 414: dffre_s #(1) i_valid_packet_dly (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 414, 1), nullptr)
      << "dffre_s at line 414";
  // line 478: dff_s #(8) i_inq_rdptr_dec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 478, 1), nullptr)
      << "dff_s at line 478";
  // line 496: dff_s #(8) i_inq_div_rdptr_dec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 496, 1), nullptr)
      << "dff_s at line 496";
  // line 514: dff_s #16 i_inq_rdaddr_del_dec (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 514, 1), nullptr)
      << "dff_s at line 514";
  // line 543: dffre_s #(3) i_inq_pipe0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 543, 1), nullptr)
      << "dffre_s at line 543";
  // line 556: dffre_s #(3) i_inq_pipe1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 556, 1), nullptr)
      << "dffre_s at line 556";
  // line 569: dffre_s #(3) i_inq_pipe2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 569, 1), nullptr)
      << "dffre_s at line 569";
  // line 582: dffre_s #(3) i_inq_pipe3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 582, 1), nullptr)
      << "dffre_s at line 582";
  // line 595: dffre_s #(3) i_inq_pipe4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 595, 1), nullptr)
      << "dffre_s at line 595";
  // line 608: dffre_s #(3) i_inq_pipe5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 608, 1), nullptr)
      << "dffre_s at line 608";
  // line 621: dffre_s #(3) i_inq_pipe6 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 621, 1), nullptr)
      << "dffre_s at line 621";
  // line 634: dffre_s #(3) i_inq_pipe7 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 634, 1), nullptr)
      << "dffre_s at line 634";
  // line 647: dffre_s #(3) i_inq_pipe8 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 647, 1), nullptr)
      << "dffre_s at line 647";
  // line 660: dffre_s #(3) i_inq_pipe9 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 660, 1), nullptr)
      << "dffre_s at line 660";
  // line 673: dffre_s #(3) i_inq_pipe10 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 673, 1), nullptr)
      << "dffre_s at line 673";
  // line 686: dffre_s #(3) i_inq_pipe11 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 686, 1), nullptr)
      << "dffre_s at line 686";
  // line 699: dffre_s #(3) i_inq_pipe12 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 699, 1), nullptr)
      << "dffre_s at line 699";
  // line 712: dffre_s #(3) i_inq_pipe13 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 712, 1), nullptr)
      << "dffre_s at line 712";
  // line 725: dffre_s #(3) i_inq_pipe14 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 725, 1), nullptr)
      << "dffre_s at line 725";
  // line 738: dffre_s #(3) i_inq_pipe15 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 738, 1), nullptr)
      << "dffre_s at line 738";
  // line 814: dffre_s #(1) i_inq_adda_dly (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 814, 1), nullptr)
      << "dffre_s at line 814";
  // line 827: dffre_s #(1) i_inq_mula_dly (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 827, 1), nullptr)
      << "dffre_s at line 827";
  // line 840: dffre_s #(1) i_inq_diva_dly (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 840, 1), nullptr)
      << "dffre_s at line 840";
  // line 853: dffre_s #(1) i_d1stg_step_dly (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 853, 1), nullptr)
      << "dffre_s at line 853";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
