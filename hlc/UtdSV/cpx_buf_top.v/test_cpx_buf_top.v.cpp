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
// Arguments: cpx_buf_top.v.hlc
// Source: tests/UtdSV/cpx_buf_top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpxBufTopVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpx_buf_top.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpxBufTopVTest, ReportsUnsupportedTypespec) {
  // line 439: cpx_buf_pm pm1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pm"), 439, 3), nullptr)
      << "cpx_buf_pm at line 439";
  // line 448: cpx_buf_pm pm2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pm"), 448, 3), nullptr)
      << "cpx_buf_pm at line 448";
  // line 502: cpx_buf_pm_even pm1_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pm_even"), 502, 4), nullptr)
      << "cpx_buf_pm_even at line 502";
  // line 591: cpx_buf_pm_even pm2_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pm_even"), 591, 4), nullptr)
      << "cpx_buf_pm_even at line 591";
  // line 679: cpx_buf_pm_even pm1_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pm_even"), 679, 4), nullptr)
      << "cpx_buf_pm_even at line 679";
  // line 767: cpx_buf_pm_even pm2_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pm_even"), 767, 4), nullptr)
      << "cpx_buf_pm_even at line 767";
  // line 827: cpx_buf_pt pt0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pt"), 827, 4), nullptr)
      << "cpx_buf_pt at line 827";
  // line 856: cpx_buf_pt pt3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pt"), 856, 4), nullptr)
      << "cpx_buf_pt at line 856";
  // line 886: cpx_buf_pt pt1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pt"), 886, 4), nullptr)
      << "cpx_buf_pt at line 886";
  // line 914: cpx_buf_pt pt2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pt"), 914, 4), nullptr)
      << "cpx_buf_pt at line 914";
  // line 943: cpx_buf_pt fp(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pt"), 943, 4), nullptr)
      << "cpx_buf_pt at line 943";
  // line 971: cpx_buf_pt io(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pt"), 971, 4), nullptr)
      << "cpx_buf_pt at line 971";
  // line 984: cpx_buf_p0 p0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p0"), 984, 5), nullptr)
      << "cpx_buf_p0 at line 984";
  // line 1041: cpx_buf_p0_even p0_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p0_even"), 1041, 4), nullptr)
      << "cpx_buf_p0_even at line 1041";
  // line 1130: cpx_buf_p0_even p0_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p0_even"), 1130, 4), nullptr)
      << "cpx_buf_p0_even at line 1130";
  // line 1337: cpx_buf_p1 p1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p1"), 1337, 4), nullptr)
      << "cpx_buf_p1 at line 1337";
  // line 1512: cpx_fpbuf_p0 fpbuf_p0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_fpbuf_p0"), 1512, 4), nullptr)
      << "cpx_fpbuf_p0 at line 1512";
  // line 1602: cpx_fpbuf_p1 fpbuf_p1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_fpbuf_p1"), 1602, 4), nullptr)
      << "cpx_fpbuf_p1 at line 1602";
  // line 1731: cpx_buf_pdl_even pdl_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pdl_even"), 1731, 4), nullptr)
      << "cpx_buf_pdl_even at line 1731";
  // line 1819: cpx_buf_pdl_even pdl_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pdl_even"), 1819, 4), nullptr)
      << "cpx_buf_pdl_even at line 1819";
  // line 2026: cpx_buf_p3 p3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p3"), 2026, 1), nullptr)
      << "cpx_buf_p3 at line 2026";
  // line 2247: cpx_buf_pdr_even pdr_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pdr_even"), 2247, 4), nullptr)
      << "cpx_buf_pdr_even at line 2247";
  // line 2335: cpx_buf_pdr_even pdr_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_pdr_even"), 2335, 4), nullptr)
      << "cpx_buf_pdr_even at line 2335";
  // line 2378: cpx_buf_p4 p4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p4"), 2378, 4), nullptr)
      << "cpx_buf_p4 at line 2378";
  // line 2437: cpx_buf_p4_even p4_even(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p4_even"), 2437, 3), nullptr)
      << "cpx_buf_p4_even at line 2437";
  // line 2525: cpx_buf_p4_even p4_odd(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_p4_even"), 2525, 1), nullptr)
      << "cpx_buf_p4_even at line 2525";
  // line 2583: cpx_datacx2_ff ff0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2583, 4), nullptr)
      << "cpx_datacx2_ff at line 2583";
  // line 2609: cpx_datacx2_ff ff1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2609, 4), nullptr)
      << "cpx_datacx2_ff at line 2609";
  // line 2635: cpx_datacx2_ff ff2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2635, 4), nullptr)
      << "cpx_datacx2_ff at line 2635";
  // line 2661: cpx_datacx2_ff ff3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2661, 4), nullptr)
      << "cpx_datacx2_ff at line 2661";
  // line 2687: cpx_datacx2_ff ff4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2687, 4), nullptr)
      << "cpx_datacx2_ff at line 2687";
  // line 2713: cpx_datacx2_ff ff5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2713, 4), nullptr)
      << "cpx_datacx2_ff at line 2713";
  // line 2739: cpx_datacx2_ff ff6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2739, 4), nullptr)
      << "cpx_datacx2_ff at line 2739";
  // line 2765: cpx_datacx2_ff ff7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_datacx2_ff"), 2765, 4), nullptr)
      << "cpx_datacx2_ff at line 2765";
  // line 2786: io_cpx_reqdata_ff ff_io(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("io_cpx_reqdata_ff"), 2786, 5), nullptr)
      << "io_cpx_reqdata_ff at line 2786";
  // line 2807: cpx_io_grant_ff ff_io_grant(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_io_grant_ff"), 2807, 4), nullptr)
      << "cpx_io_grant_ff at line 2807";
  // line 2821: cpx_databuf_ca buf_fp_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca"), 2821, 4), nullptr)
      << "cpx_databuf_ca at line 2821";
  // line 2831: cpx_databuf_ca2 buf2_fp_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca2"), 2831, 4), nullptr)
      << "cpx_databuf_ca2 at line 2831";
  // line 2841: cpx_databuf_ca buf_sctag0_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca"), 2841, 4), nullptr)
      << "cpx_databuf_ca at line 2841";
  // line 2846: cpx_databuf_ca buf_sctag1_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca"), 2846, 4), nullptr)
      << "cpx_databuf_ca at line 2846";
  // line 2851: cpx_databuf_ca buf_sctag2_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca"), 2851, 4), nullptr)
      << "cpx_databuf_ca at line 2851";
  // line 2856: cpx_databuf_ca buf_sctag3_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca"), 2856, 4), nullptr)
      << "cpx_databuf_ca at line 2856";
  // line 2866: cpx_databuf_ca buf1_io_cpx_data(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_databuf_ca"), 2866, 4), nullptr)
      << "cpx_databuf_ca at line 2866";
  // line 2880: cpx_buf_io buf1_io(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_io"), 2880, 7), nullptr)
      << "cpx_buf_io at line 2880";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
