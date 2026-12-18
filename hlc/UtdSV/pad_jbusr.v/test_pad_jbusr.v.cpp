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
// Arguments: pad_jbusr.v.hlc
// Source: tests/UtdSV/pad_jbusr.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadJbusrVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pad_jbusr.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadJbusrVTest, ReportsUnsupportedTypespec) {
  // line 333: bw_u1_buf_15x I225_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 333, 1), nullptr)
      << "bw_u1_buf_15x at line 333";
  // line 336: bw_u1_buf_15x I228 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 336, 1), nullptr)
      << "bw_u1_buf_15x at line 336";
  // line 339: bw_u1_buf_40x I165_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 339, 1), nullptr)
      << "bw_u1_buf_40x at line 339";
  // line 342: bw_u1_buf_15x I229 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 342, 1), nullptr)
      << "bw_u1_buf_15x at line 342";
  // line 345: bw_u1_buf_40x I166_8_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 345, 1), nullptr)
      << "bw_u1_buf_40x at line 345";
  // line 348: bw_u1_buf_15x I201_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 348, 1), nullptr)
      << "bw_u1_buf_15x at line 348";
  // line 351: bw_io_dtl_padx12 I2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 351, 1), nullptr)
      << "bw_io_dtl_padx12 at line 351";
  // line 389: bw_io_dtl_padx12 I61 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 389, 1), nullptr)
      << "bw_io_dtl_padx12 at line 389";
  // line 427: bw_u1_buf_15x I205_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 427, 1), nullptr)
      << "bw_u1_buf_15x at line 427";
  // line 430: bw_u1_buf_15x I230 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 430, 1), nullptr)
      << "bw_u1_buf_15x at line 430";
  // line 433: bw_io_dtl_rpt I3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 433, 1), nullptr)
      << "bw_io_dtl_rpt at line 433";
  // line 476: bw_u1_buf_15x I209_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 476, 1), nullptr)
      << "bw_u1_buf_15x at line 476";
  // line 479: bw_u1_buf_15x I231 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 479, 1), nullptr)
      << "bw_u1_buf_15x at line 479";
  // line 482: bw_u1_buf_30x I149_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 482, 1), nullptr)
      << "bw_u1_buf_30x at line 482";
  // line 485: bw_u1_buf_30x I148_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 485, 1), nullptr)
      << "bw_u1_buf_30x at line 485";
  // line 488: bw_io_dtl_rpt I63 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 488, 1), nullptr)
      << "bw_io_dtl_rpt at line 488";
  // line 535: bw_io_dtl_rpt I4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 535, 1), nullptr)
      << "bw_io_dtl_rpt at line 535";
  // line 574: bw_io_dtl_padx12 I5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 574, 1), nullptr)
      << "bw_io_dtl_padx12 at line 574";
  // line 608: bw_io_dtl_rpt I64 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 608, 1), nullptr)
      << "bw_io_dtl_rpt at line 608";
  // line 655: bw_u1_buf_15x I211_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 655, 1), nullptr)
      << "bw_u1_buf_15x at line 655";
  // line 658: bw_u1_buf_15x I251_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 658, 1), nullptr)
      << "bw_u1_buf_15x at line 658";
  // line 661: bw_u1_buf_15x I250_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 661, 1), nullptr)
      << "bw_u1_buf_15x at line 661";
  // line 664: bw_u1_buf_15x I225_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 664, 1), nullptr)
      << "bw_u1_buf_15x at line 664";
  // line 667: bw_u1_buf_40x I165_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 667, 1), nullptr)
      << "bw_u1_buf_40x at line 667";
  // line 670: bw_clk_cl_jbusr_jbus I69 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_jbusr_jbus"), 670, 1), nullptr)
      << "bw_clk_cl_jbusr_jbus at line 670";
  // line 683: bw_u1_buf_40x I166_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 683, 1), nullptr)
      << "bw_u1_buf_40x at line 683";
  // line 686: bw_io_dtl_drv I140 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_drv"), 686, 1), nullptr)
      << "bw_io_dtl_drv at line 686";
  // line 699: bw_u1_buf_15x I202_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 699, 1), nullptr)
      << "bw_u1_buf_15x at line 699";
  // line 702: bw_u1_buf_30x I148_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 702, 1), nullptr)
      << "bw_u1_buf_30x at line 702";
  // line 705: bw_u1_buf_30x I149_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 705, 1), nullptr)
      << "bw_u1_buf_30x at line 705";
  // line 708: bw_u1_buf_30x I144 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 708, 1), nullptr)
      << "bw_u1_buf_30x at line 708";
  // line 711: bw_u1_buf_15x I212_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 711, 1), nullptr)
      << "bw_u1_buf_15x at line 711";
  // line 714: bw_u1_buf_15x I250_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 714, 1), nullptr)
      << "bw_u1_buf_15x at line 714";
  // line 717: bw_u1_buf_30x I243 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 717, 1), nullptr)
      << "bw_u1_buf_30x at line 717";
  // line 720: bw_dtl_impctl_pulldown I145 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_dtl_impctl_pulldown"), 720, 1), nullptr)
      << "bw_dtl_impctl_pulldown at line 720";
  // line 740: bw_u1_buf_15x I197_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 740, 1), nullptr)
      << "bw_u1_buf_15x at line 740";
  // line 743: bw_u1_buf_15x I216_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 743, 1), nullptr)
      << "bw_u1_buf_15x at line 743";
  // line 746: bw_u1_buf_15x I251_8_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 746, 1), nullptr)
      << "bw_u1_buf_15x at line 746";
  // line 749: bw_u1_buf_15x I147 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 749, 1), nullptr)
      << "bw_u1_buf_15x at line 749";
  // line 752: bw_u1_buf_15x I226_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 752, 1), nullptr)
      << "bw_u1_buf_15x at line 752";
  // line 755: bw_u1_buf_40x I166_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 755, 1), nullptr)
      << "bw_u1_buf_40x at line 755";
  // line 758: bw_u1_buf_40x I165_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 758, 1), nullptr)
      << "bw_u1_buf_40x at line 758";
  // line 761: bw_u1_buf_20x I249 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_20x"), 761, 1), nullptr)
      << "bw_u1_buf_20x at line 761";
  // line 764: bw_u1_buf_15x I202_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 764, 1), nullptr)
      << "bw_u1_buf_15x at line 764";
  // line 767: bw_u1_buf_30x I148_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 767, 1), nullptr)
      << "bw_u1_buf_30x at line 767";
  // line 770: bw_u1_scanl_2x I152 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 770, 1), nullptr)
      << "bw_u1_scanl_2x at line 770";
  // line 774: bw_u1_buf_30x I149_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 774, 1), nullptr)
      << "bw_u1_buf_30x at line 774";
  // line 777: bw_u1_scanl_2x I153 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanl_2x"), 777, 1), nullptr)
      << "bw_u1_scanl_2x at line 777";
  // line 781: bw_u1_buf_15x I212_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 781, 1), nullptr)
      << "bw_u1_buf_15x at line 781";
  // line 784: bw_u1_buf_15x I253 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 784, 1), nullptr)
      << "bw_u1_buf_15x at line 784";
  // line 787: bw_u1_buf_15x I252_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 787, 1), nullptr)
      << "bw_u1_buf_15x at line 787";
  // line 790: bw_u1_buf_15x I250_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 790, 1), nullptr)
      << "bw_u1_buf_15x at line 790";
  // line 793: bw_u1_buf_30x I155 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 793, 1), nullptr)
      << "bw_u1_buf_30x at line 793";
  // line 796: bw_u1_buf_15x I197_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 796, 1), nullptr)
      << "bw_u1_buf_15x at line 796";
  // line 799: bw_u1_buf_15x I216_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 799, 1), nullptr)
      << "bw_u1_buf_15x at line 799";
  // line 802: bw_u1_buf_15x I254 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 802, 1), nullptr)
      << "bw_u1_buf_15x at line 802";
  // line 805: bw_u1_buf_15x I251_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 805, 1), nullptr)
      << "bw_u1_buf_15x at line 805";
  // line 808: bw_u1_buf_15x I255 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 808, 1), nullptr)
      << "bw_u1_buf_15x at line 808";
  // line 811: bw_u1_buf_15x I256 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 811, 1), nullptr)
      << "bw_u1_buf_15x at line 811";
  // line 814: bw_u1_buf_15x I88 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 814, 1), nullptr)
      << "bw_u1_buf_15x at line 814";
  // line 817: bw_u1_buf_15x I257 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 817, 1), nullptr)
      << "bw_u1_buf_15x at line 817";
  // line 820: bw_u1_buf_15x I226_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 820, 1), nullptr)
      << "bw_u1_buf_15x at line 820";
  // line 823: bw_u1_buf_15x I258 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 823, 1), nullptr)
      << "bw_u1_buf_15x at line 823";
  // line 826: bw_u1_buf_40x I166_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 826, 1), nullptr)
      << "bw_u1_buf_40x at line 826";
  // line 829: bw_u1_buf_40x I165_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 829, 1), nullptr)
      << "bw_u1_buf_40x at line 829";
  // line 832: bw_u1_buf_15x I259 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 832, 1), nullptr)
      << "bw_u1_buf_15x at line 832";
  // line 835: bw_u1_buf_15x I203_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 835, 1), nullptr)
      << "bw_u1_buf_15x at line 835";
  // line 838: bw_u1_buf_30x I149_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 838, 1), nullptr)
      << "bw_u1_buf_30x at line 838";
  // line 841: bw_dtl_impctl_pullup I162 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_dtl_impctl_pullup"), 841, 1), nullptr)
      << "bw_dtl_impctl_pullup at line 841";
  // line 861: bw_u1_ckbuf_1p5x I260 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_ckbuf_1p5x"), 861, 1), nullptr)
      << "bw_u1_ckbuf_1p5x at line 861";
  // line 864: bw_u1_buf_30x I148_8_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 864, 1), nullptr)
      << "bw_u1_buf_30x at line 864";
  // line 867: bw_u1_buf_15x I213_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 867, 1), nullptr)
      << "bw_u1_buf_15x at line 867";
  // line 870: bw_u1_buf_15x I252_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 870, 1), nullptr)
      << "bw_u1_buf_15x at line 870";
  // line 873: bw_u1_buf_15x I251_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 873, 1), nullptr)
      << "bw_u1_buf_15x at line 873";
  // line 876: bw_u1_buf_15x I250_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 876, 1), nullptr)
      << "bw_u1_buf_15x at line 876";
  // line 879: bw_u1_buf_15x I198_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 879, 1), nullptr)
      << "bw_u1_buf_15x at line 879";
  // line 882: bw_u1_buf_15x I217_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 882, 1), nullptr)
      << "bw_u1_buf_15x at line 882";
  // line 885: bw_io_dtl_rpt I17 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 885, 1), nullptr)
      << "bw_io_dtl_rpt at line 885";
  // line 924: bw_u1_buf_15x I223_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 924, 1), nullptr)
      << "bw_u1_buf_15x at line 924";
  // line 927: bw_u1_buf_40x I165_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 927, 1), nullptr)
      << "bw_u1_buf_40x at line 927";
  // line 930: bw_u1_buf_15x I227_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 930, 1), nullptr)
      << "bw_u1_buf_15x at line 930";
  // line 933: bw_u1_buf_40x I166_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 933, 1), nullptr)
      << "bw_u1_buf_40x at line 933";
  // line 936: bw_u1_buf_15x I203_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 936, 1), nullptr)
      << "bw_u1_buf_15x at line 936";
  // line 939: bw_u1_buf_30x I171 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 939, 1), nullptr)
      << "bw_u1_buf_30x at line 939";
  // line 942: bw_io_dtl_rpt I20 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 942, 1), nullptr)
      << "bw_io_dtl_rpt at line 942";
  // line 985: bw_u1_buf_30x I149_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 985, 1), nullptr)
      << "bw_u1_buf_30x at line 985";
  // line 988: bw_u1_buf_30x I148_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 988, 1), nullptr)
      << "bw_u1_buf_30x at line 988";
  // line 991: bw_u1_buf_10x I173 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_10x"), 991, 1), nullptr)
      << "bw_u1_buf_10x at line 991";
  // line 994: bw_u1_inv_8x I174 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_inv_8x"), 994, 1), nullptr)
      << "bw_u1_inv_8x at line 994";
  // line 997: bw_u1_buf_15x I213_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 997, 1), nullptr)
      << "bw_u1_buf_15x at line 997";
  // line 1000: bw_u1_buf_15x I251_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1000, 1), nullptr)
      << "bw_u1_buf_15x at line 1000";
  // line 1003: bw_u1_buf_15x I250_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1003, 1), nullptr)
      << "bw_u1_buf_15x at line 1003";
  // line 1006: bw_u1_buf_15x I198_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1006, 1), nullptr)
      << "bw_u1_buf_15x at line 1006";
  // line 1009: bw_u1_buf_15x I217_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1009, 1), nullptr)
      << "bw_u1_buf_15x at line 1009";
  // line 1012: bw_u1_buf_15x I223_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1012, 1), nullptr)
      << "bw_u1_buf_15x at line 1012";
  // line 1015: bw_u1_buf_40x I165_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 1015, 1), nullptr)
      << "bw_u1_buf_40x at line 1015";
  // line 1018: bw_u1_buf_15x I227_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1018, 1), nullptr)
      << "bw_u1_buf_15x at line 1018";
  // line 1021: bw_u1_buf_40x I166_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 1021, 1), nullptr)
      << "bw_u1_buf_40x at line 1021";
  // line 1024: bw_u1_buf_15x I200_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1024, 1), nullptr)
      << "bw_u1_buf_15x at line 1024";
  // line 1027: bw_u1_buf_15x I204_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1027, 1), nullptr)
      << "bw_u1_buf_15x at line 1027";
  // line 1030: bw_u1_buf_15x I208_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1030, 1), nullptr)
      << "bw_u1_buf_15x at line 1030";
  // line 1033: bw_u1_buf_30x I148_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 1033, 1), nullptr)
      << "bw_u1_buf_30x at line 1033";
  // line 1036: bw_u1_buf_30x I149_8_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 1036, 1), nullptr)
      << "bw_u1_buf_30x at line 1036";
  // line 1039: bw_u1_buf_15x I210_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1039, 1), nullptr)
      << "bw_u1_buf_15x at line 1039";
  // line 1042: bw_u1_buf_15x I250_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1042, 1), nullptr)
      << "bw_u1_buf_15x at line 1042";
  // line 1045: bw_u1_buf_15x I251_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1045, 1), nullptr)
      << "bw_u1_buf_15x at line 1045";
  // line 1048: bw_zckgatedcap_h I156_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_zckgatedcap_h"), 1048, 1), nullptr)
      << "bw_zckgatedcap_h at line 1048";
  // line 1050: bw_u1_buf_15x I206 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1050, 1), nullptr)
      << "bw_u1_buf_15x at line 1050";
  // line 1053: bw_io_dtl_padx12 I37 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx12"), 1053, 1), nullptr)
      << "bw_io_dtl_padx12 at line 1053";
  // line 1091: bw_u1_buf_15x I224_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1091, 1), nullptr)
      << "bw_u1_buf_15x at line 1091";
  // line 1094: bw_u1_buf_40x I166_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 1094, 1), nullptr)
      << "bw_u1_buf_40x at line 1094";
  // line 1097: bw_io_dtl_pad_r3 I38 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_pad_r3"), 1097, 1), nullptr)
      << "bw_io_dtl_pad_r3 at line 1097";
  // line 1152: bw_u1_buf_40x I165_8_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 1152, 1), nullptr)
      << "bw_u1_buf_40x at line 1152";
  // line 1155: bw_io_dtl_pad_pack12 I39 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_pad_pack12"), 1155, 1), nullptr)
      << "bw_io_dtl_pad_pack12 at line 1155";
  // line 1191: bw_u1_buf_15x I200_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1191, 1), nullptr)
      << "bw_u1_buf_15x at line 1191";
  // line 1194: bw_u1_buf_15x I204_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1194, 1), nullptr)
      << "bw_u1_buf_15x at line 1194";
  // line 1197: bw_io_dtl_padx8 I40 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_padx8"), 1197, 1), nullptr)
      << "bw_io_dtl_padx8 at line 1197";
  // line 1231: bw_u1_buf_15x I208_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1231, 1), nullptr)
      << "bw_u1_buf_15x at line 1231";
  // line 1234: bw_u1_buf_30x I148_5_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 1234, 1), nullptr)
      << "bw_u1_buf_30x at line 1234";
  // line 1237: bw_io_dtl_pad_adp I41 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_pad_adp"), 1237, 1), nullptr)
      << "bw_io_dtl_pad_adp at line 1237";
  // line 1279: bw_u1_buf_30x I149_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 1279, 1), nullptr)
      << "bw_u1_buf_30x at line 1279";
  // line 1282: bw_u1_buf_15x I210_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1282, 1), nullptr)
      << "bw_u1_buf_15x at line 1282";
  // line 1285: bw_u1_buf_15x I115 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1285, 1), nullptr)
      << "bw_u1_buf_15x at line 1285";
  // line 1288: bw_u1_buf_15x I250_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1288, 1), nullptr)
      << "bw_u1_buf_15x at line 1288";
  // line 1291: bw_u1_buf_15x I251_3_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1291, 1), nullptr)
      << "bw_u1_buf_15x at line 1291";
  // line 1294: bw_zckgatedcap_h I156_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_zckgatedcap_h"), 1294, 1), nullptr)
      << "bw_zckgatedcap_h at line 1294";
  // line 1296: bw_u1_buf_15x I224_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1296, 1), nullptr)
      << "bw_u1_buf_15x at line 1296";
  // line 1299: bw_u1_buf_40x I166_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 1299, 1), nullptr)
      << "bw_u1_buf_40x at line 1299";
  // line 1302: bw_u1_buf_40x I165_7_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_40x"), 1302, 1), nullptr)
      << "bw_u1_buf_40x at line 1302";
  // line 1305: bw_u1_buf_15x I201_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1305, 1), nullptr)
      << "bw_u1_buf_15x at line 1305";
  // line 1308: bw_u1_buf_15x I205_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1308, 1), nullptr)
      << "bw_u1_buf_15x at line 1308";
  // line 1311: bw_u1_buf_15x I209_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1311, 1), nullptr)
      << "bw_u1_buf_15x at line 1311";
  // line 1314: bw_u1_buf_30x I149_6_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 1314, 1), nullptr)
      << "bw_u1_buf_30x at line 1314";
  // line 1317: bw_u1_buf_30x I148_4_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_30x"), 1317, 1), nullptr)
      << "bw_u1_buf_30x at line 1317";
  // line 1320: bw_u1_buf_15x I211_1_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1320, 1), nullptr)
      << "bw_u1_buf_15x at line 1320";
  // line 1323: bw_u1_buf_15x I251_2_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1323, 1), nullptr)
      << "bw_u1_buf_15x at line 1323";
  // line 1326: bw_u1_buf_15x I250_8_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_buf_15x"), 1326, 1), nullptr)
      << "bw_u1_buf_15x at line 1326";
  // line 1329: bw_zckgatedcap_h I156_0_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_zckgatedcap_h"), 1329, 1), nullptr)
      << "bw_zckgatedcap_h at line 1329";
  // line 1331: bw_io_dtl_rpt I56 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_io_dtl_rpt"), 1331, 1), nullptr)
      << "bw_io_dtl_rpt at line 1331";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
