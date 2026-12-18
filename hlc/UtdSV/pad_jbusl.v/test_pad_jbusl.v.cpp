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
// Arguments: pad_jbusl.v.hlc
// Source: tests/UtdSV/pad_jbusl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadJbuslVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pad_jbusl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadJbuslVTest, ReportsUnsupportedTypespec) {
  // line 222: bw_io_dtl_rpt I57 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 222, 1), nullptr)
      << "bw_io_dtl_rpt at line 222";
  // line 267: bw_io_dtl_rpt I58 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 267, 1), nullptr)
      << "bw_io_dtl_rpt at line 267";
  // line 314: bw_io_dtl_padx12 I61 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 314, 1), nullptr)
      << "bw_io_dtl_padx12 at line 314";
  // line 352: bw_io_dtl_padx12 I63 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 352, 1), nullptr)
      << "bw_io_dtl_padx12 at line 352";
  // line 390: bw_u1_buf_15x I113_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 390, 1), nullptr)
      << "bw_u1_buf_15x at line 390";
  // line 393: bw_u1_buf_10x I138 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_10x"), 393, 1), nullptr)
      << "bw_u1_buf_10x at line 393";
  // line 396: bw_io_dtl_rpt I69 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 396, 1), nullptr)
      << "bw_io_dtl_rpt at line 396";
  // line 439: bw_u1_buf_15x I100_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 439, 1), nullptr)
      << "bw_u1_buf_15x at line 439";
  // line 442: bw_io_dtl_drv I140 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_drv"), 442, 1), nullptr)
      << "bw_io_dtl_drv at line 442";
  // line 455: bw_io_dtl_rpt I70 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 455, 1), nullptr)
      << "bw_io_dtl_rpt at line 455";
  // line 496: bw_u1_buf_15x I104_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 496, 1), nullptr)
      << "bw_u1_buf_15x at line 496";
  // line 499: bw_u1_buf_15x I108_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 499, 1), nullptr)
      << "bw_u1_buf_15x at line 499";
  // line 502: bw_u1_buf_15x I110_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 502, 1), nullptr)
      << "bw_u1_buf_15x at line 502";
  // line 505: bw_u1_buf_30x I144 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 505, 1), nullptr)
      << "bw_u1_buf_30x at line 505";
  // line 508: bw_u1_buf_15x I114_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 508, 1), nullptr)
      << "bw_u1_buf_15x at line 508";
  // line 511: bw_u1_buf_15x I147 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 511, 1), nullptr)
      << "bw_u1_buf_15x at line 511";
  // line 514: bw_u1_buf_15x I100_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 514, 1), nullptr)
      << "bw_u1_buf_15x at line 514";
  // line 517: bw_u1_buf_20x I150 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_20x"), 517, 1), nullptr)
      << "bw_u1_buf_20x at line 517";
  // line 520: bw_u1_buf_15x I104_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 520, 1), nullptr)
      << "bw_u1_buf_15x at line 520";
  // line 523: bw_clk_cl_jbusl_jbus I80 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_jbusl_jbus"), 523, 1), nullptr)
      << "bw_clk_cl_jbusl_jbus at line 523";
  // line 536: bw_u1_buf_15x I108_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 536, 1), nullptr)
      << "bw_u1_buf_15x at line 536";
  // line 539: bw_u1_buf_10x I148_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_10x"), 539, 1), nullptr)
      << "bw_u1_buf_10x at line 539";
  // line 542: bw_u1_scanl_2x I152 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 542, 1), nullptr)
      << "bw_u1_scanl_2x at line 542";
  // line 546: bw_u1_scanl_2x I153 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 546, 1), nullptr)
      << "bw_u1_scanl_2x at line 546";
  // line 550: bw_u1_buf_15x I110_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 550, 1), nullptr)
      << "bw_u1_buf_15x at line 550";
  // line 553: bw_u1_ckbuf_1p5x I154 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_ckbuf_1p5x"), 553, 1), nullptr)
      << "bw_u1_ckbuf_1p5x at line 553";
  // line 556: bw_u1_buf_15x I114_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 556, 1), nullptr)
      << "bw_u1_buf_15x at line 556";
  // line 559: bw_u1_buf_30x I155 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 559, 1), nullptr)
      << "bw_u1_buf_30x at line 559";
  // line 562: bw_u1_buf_15x I88 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 562, 1), nullptr)
      << "bw_u1_buf_15x at line 562";
  // line 565: bw_u1_buf_15x I105_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 565, 1), nullptr)
      << "bw_u1_buf_15x at line 565";
  // line 568: bw_u1_buf_15x I109_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 568, 1), nullptr)
      << "bw_u1_buf_15x at line 568";
  // line 571: bw_u1_buf_15x I91 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 571, 1), nullptr)
      << "bw_u1_buf_15x at line 571";
  // line 574: bw_u1_buf_10x I148_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_10x"), 574, 1), nullptr)
      << "bw_u1_buf_10x at line 574";
  // line 577: bw_u1_buf_15x I111_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 577, 1), nullptr)
      << "bw_u1_buf_15x at line 577";
  // line 580: bw_u1_buf_15x I93 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 580, 1), nullptr)
      << "bw_u1_buf_15x at line 580";
  // line 583: bw_u1_buf_15x I95 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 583, 1), nullptr)
      << "bw_u1_buf_15x at line 583";
  // line 586: bw_u1_buf_15x I97 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 586, 1), nullptr)
      << "bw_u1_buf_15x at line 586";
  // line 589: bw_u1_buf_15x I105_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 589, 1), nullptr)
      << "bw_u1_buf_15x at line 589";
  // line 592: bw_u1_buf_15x I109_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 592, 1), nullptr)
      << "bw_u1_buf_15x at line 592";
  // line 595: bw_u1_buf_10x I149_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_10x"), 595, 1), nullptr)
      << "bw_u1_buf_10x at line 595";
  // line 598: bw_u1_buf_15x I111_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 598, 1), nullptr)
      << "bw_u1_buf_15x at line 598";
  // line 601: bw_u1_buf_20x I151_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_20x"), 601, 1), nullptr)
      << "bw_u1_buf_20x at line 601";
  // line 604: bw_u1_buf_15x I106_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 604, 1), nullptr)
      << "bw_u1_buf_15x at line 604";
  // line 607: bw_u1_buf_10x I149_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_10x"), 607, 1), nullptr)
      << "bw_u1_buf_10x at line 607";
  // line 610: bw_u1_buf_15x I112_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 610, 1), nullptr)
      << "bw_u1_buf_15x at line 610";
  // line 613: bw_u1_buf_20x I151_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_20x"), 613, 1), nullptr)
      << "bw_u1_buf_20x at line 613";
  // line 616: bw_zckgatedcap_h I156_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_zckgatedcap_h"), 616, 1), nullptr)
      << "bw_zckgatedcap_h at line 616";
  // line 618: bw_io_dtl_padx11 I38 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx11"), 618, 1), nullptr)
      << "bw_io_dtl_padx11 at line 618";
  // line 655: bw_io_dtl_padx12 I39 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 655, 1), nullptr)
      << "bw_io_dtl_padx12 at line 655";
  // line 693: bw_u1_buf_15x I106_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 693, 1), nullptr)
      << "bw_u1_buf_15x at line 693";
  // line 696: bw_u1_buf_15x I115 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 696, 1), nullptr)
      << "bw_u1_buf_15x at line 696";
  // line 699: bw_u1_buf_15x I112_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 699, 1), nullptr)
      << "bw_u1_buf_15x at line 699";
  // line 702: bw_zckgatedcap_h I156_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_zckgatedcap_h"), 702, 1), nullptr)
      << "bw_zckgatedcap_h at line 702";
  // line 704: bw_u1_buf_15x I117 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 704, 1), nullptr)
      << "bw_u1_buf_15x at line 704";
  // line 707: bw_io_dtl_rpt I51 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 707, 1), nullptr)
      << "bw_io_dtl_rpt at line 707";
  // line 754: bw_io_dtl_padx12 I52 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 754, 1), nullptr)
      << "bw_io_dtl_padx12 at line 754";
  // line 792: bw_io_dtl_rpt I53 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 792, 1), nullptr)
      << "bw_io_dtl_rpt at line 792";
  // line 835: bw_u1_buf_15x I113_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 835, 1), nullptr)
      << "bw_u1_buf_15x at line 835";
  // line 838: bw_io_dtl_padx12 I55 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 838, 1), nullptr)
      << "bw_io_dtl_padx12 at line 838";
  // line 872: bw_zckgatedcap_h I156_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_zckgatedcap_h"), 872, 1), nullptr)
      << "bw_zckgatedcap_h at line 872";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
