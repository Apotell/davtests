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
// Arguments: flop_rptrs_xb1.v.hlc
// Source: tests/UtdSV/flop_rptrs_xb1.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FlopRptrsXb1VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "flop_rptrs_xb1.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FlopRptrsXb1VTest, ReportsUnsupportedTypespec) {
  // line 83: bw_u1_ckbuf_33x I73
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_ckbuf_33x"), 83, 4), nullptr)
      << "bw_u1_ckbuf_33x at line 83";
  // line 100: bw_u1_soffasr_2x spare_ff_5_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 100, 4), nullptr)
      << "bw_u1_soffasr_2x at line 100";
  // line 115: bw_u1_soffasr_2x spare_ff_4_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 115, 4), nullptr)
      << "bw_u1_soffasr_2x at line 115";
  // line 129: bw_u1_soffasr_2x spare_ff_3_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 129, 4), nullptr)
      << "bw_u1_soffasr_2x at line 129";
  // line 143: bw_u1_soffasr_2x spare_ff_2_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 143, 4), nullptr)
      << "bw_u1_soffasr_2x at line 143";
  // line 157: bw_u1_soffasr_2x spare_ff_1_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 157, 4), nullptr)
      << "bw_u1_soffasr_2x at line 157";
  // line 171: bw_u1_soffasr_2x spare_ff_0_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 171, 4), nullptr)
      << "bw_u1_soffasr_2x at line 171";
  // line 196: bw_u1_soffasr_2x cken_ff_25_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 196, 4), nullptr)
      << "bw_u1_soffasr_2x at line 196";
  // line 209: bw_u1_soffasr_2x cken_ff_24_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 209, 4), nullptr)
      << "bw_u1_soffasr_2x at line 209";
  // line 222: bw_u1_soffasr_2x cken_ff_23_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 222, 4), nullptr)
      << "bw_u1_soffasr_2x at line 222";
  // line 235: bw_u1_soffasr_2x cken_ff_22_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 235, 4), nullptr)
      << "bw_u1_soffasr_2x at line 235";
  // line 248: bw_u1_soffasr_2x cken_ff_21_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 248, 4), nullptr)
      << "bw_u1_soffasr_2x at line 248";
  // line 261: bw_u1_soffasr_2x cken_ff_20_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 261, 4), nullptr)
      << "bw_u1_soffasr_2x at line 261";
  // line 274: bw_u1_soffasr_2x cken_ff_19_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 274, 4), nullptr)
      << "bw_u1_soffasr_2x at line 274";
  // line 287: bw_u1_soffasr_2x cken_ff_18_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 287, 4), nullptr)
      << "bw_u1_soffasr_2x at line 287";
  // line 300: bw_u1_soffasr_2x cken_ff_17_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 300, 4), nullptr)
      << "bw_u1_soffasr_2x at line 300";
  // line 313: bw_u1_soffasr_2x cken_ff_16_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 313, 4), nullptr)
      << "bw_u1_soffasr_2x at line 313";
  // line 326: bw_u1_soffasr_2x cken_ff_15_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 326, 4), nullptr)
      << "bw_u1_soffasr_2x at line 326";
  // line 339: bw_u1_soffasr_2x cken_ff_14_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 339, 4), nullptr)
      << "bw_u1_soffasr_2x at line 339";
  // line 352: bw_u1_soffasr_2x cken_ff_13_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 352, 4), nullptr)
      << "bw_u1_soffasr_2x at line 352";
  // line 365: bw_u1_soffasr_2x cken_ff_12_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 365, 4), nullptr)
      << "bw_u1_soffasr_2x at line 365";
  // line 378: bw_u1_soffasr_2x cken_ff_11_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 378, 4), nullptr)
      << "bw_u1_soffasr_2x at line 378";
  // line 391: bw_u1_soffasr_2x cken_ff_10_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 391, 4), nullptr)
      << "bw_u1_soffasr_2x at line 391";
  // line 404: bw_u1_soffasr_2x cken_ff_9_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 404, 4), nullptr)
      << "bw_u1_soffasr_2x at line 404";
  // line 417: bw_u1_soffasr_2x cken_ff_8_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 417, 4), nullptr)
      << "bw_u1_soffasr_2x at line 417";
  // line 430: bw_u1_soffasr_2x cken_ff_7_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 430, 4), nullptr)
      << "bw_u1_soffasr_2x at line 430";
  // line 443: bw_u1_soffasr_2x cken_ff_6_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 443, 4), nullptr)
      << "bw_u1_soffasr_2x at line 443";
  // line 456: bw_u1_soffasr_2x cken_ff_5_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 456, 4), nullptr)
      << "bw_u1_soffasr_2x at line 456";
  // line 469: bw_u1_soffasr_2x cken_ff_4_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 469, 4), nullptr)
      << "bw_u1_soffasr_2x at line 469";
  // line 482: bw_u1_soffasr_2x cken_ff_3_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 482, 4), nullptr)
      << "bw_u1_soffasr_2x at line 482";
  // line 495: bw_u1_soffasr_2x cken_ff_2_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 495, 4), nullptr)
      << "bw_u1_soffasr_2x at line 495";
  // line 508: bw_u1_soffasr_2x cken_ff_1_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 508, 4), nullptr)
      << "bw_u1_soffasr_2x at line 508";
  // line 521: bw_u1_soffasr_2x cken_ff_0_
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 521, 4), nullptr)
      << "bw_u1_soffasr_2x at line 521";
  // line 541: bw_u1_soffasr_2x ddrsync1_ff
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 541, 4), nullptr)
      << "bw_u1_soffasr_2x at line 541";
  // line 556: bw_u1_soffasr_2x ddrsync2_ff
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 556, 4), nullptr)
      << "bw_u1_soffasr_2x at line 556";
  // line 571: bw_u1_soffasr_2x jbussync1_ff
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 571, 4), nullptr)
      << "bw_u1_soffasr_2x at line 571";
  // line 586: bw_u1_soffasr_2x jbussync2_ff
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 586, 4), nullptr)
      << "bw_u1_soffasr_2x at line 586";
  // line 601: bw_u1_soffasr_2x gdbginit_ff
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 601, 4), nullptr)
      << "bw_u1_soffasr_2x at line 601";
  // line 616: bw_u1_soffasr_2x gclk_ff
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 616, 4), nullptr)
      << "bw_u1_soffasr_2x at line 616";
  // line 636: bw_u1_scanlg_2x scanout_latch
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanlg_2x"), 636, 4), nullptr)
      << "bw_u1_scanlg_2x at line 636";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
