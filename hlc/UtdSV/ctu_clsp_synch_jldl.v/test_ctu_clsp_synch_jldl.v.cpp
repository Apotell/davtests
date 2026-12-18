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
// Arguments: ctu_clsp_synch_jldl.v.hlc
// Source: tests/UtdSV/ctu_clsp_synch_jldl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspSynchJldlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_synch_jldl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspSynchJldlVTest, ReportsUnsupportedTypespec) {
  // line 117: dffrle_ns u_start_clk_dl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 117, 5), nullptr)
      << "dffrle_ns at line 117";
  // line 132: ctu_synch_cl_dl u_ctu_dram02_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 132, 5), nullptr)
      << "ctu_synch_cl_dl at line 132";
  // line 139: ctu_synch_cl_dl u_ctu_dram13_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 139, 5), nullptr)
      << "ctu_synch_cl_dl at line 139";
  // line 156: ctu_synch_jl_dl #(3) u_ctu_ddr0_dll_delayctr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 156, 5), nullptr)
      << "ctu_synch_jl_dl at line 156";
  // line 166: ctu_synch_jl_dl #(3) u_ctu_ddr1_dll_delayctr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 166, 5), nullptr)
      << "ctu_synch_jl_dl at line 166";
  // line 176: ctu_synch_jl_dl #(3) u_ctu_ddr2_dll_delayctr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 176, 5), nullptr)
      << "ctu_synch_jl_dl at line 176";
  // line 186: ctu_synch_jl_dl #(3) u_ctu_ddr3_dll_delayctr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 186, 5), nullptr)
      << "ctu_synch_jl_dl at line 186";
  // line 205: ctu_synch_jl_dl u_ctu_dll0_byp_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 205, 5), nullptr)
      << "ctu_synch_jl_dl at line 205";
  // line 215: ctu_synch_jl_dl u_ctu_dll1_byp_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 215, 5), nullptr)
      << "ctu_synch_jl_dl at line 215";
  // line 225: ctu_synch_jl_dl u_ctu_dll2_byp_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 225, 5), nullptr)
      << "ctu_synch_jl_dl at line 225";
  // line 235: ctu_synch_jl_dl u_ctu_dll3_byp_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 235, 5), nullptr)
      << "ctu_synch_jl_dl at line 235";
  // line 254: ctu_synch_jl_dl #(5) u_ctu_dll0_byp_val(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 254, 5), nullptr)
      << "ctu_synch_jl_dl at line 254";
  // line 264: ctu_synch_jl_dl #(5) u_ctu_dll1_byp_val(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 264, 5), nullptr)
      << "ctu_synch_jl_dl at line 264";
  // line 274: ctu_synch_jl_dl #(5) u_ctu_dll2_byp_val(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 274, 5), nullptr)
      << "ctu_synch_jl_dl at line 274";
  // line 284: ctu_synch_jl_dl #(5) u_ctu_dll3_byp_val(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 284, 5), nullptr)
      << "ctu_synch_jl_dl at line 284";
  // line 301: ctu_synch_cl_dl u_ctu_ddr0_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 301, 5), nullptr)
      << "ctu_synch_cl_dl at line 301";
  // line 308: ctu_synch_cl_dl u_ctu_ddr1_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 308, 5), nullptr)
      << "ctu_synch_cl_dl at line 308";
  // line 315: ctu_synch_cl_dl u_ctu_ddr2_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 315, 5), nullptr)
      << "ctu_synch_cl_dl at line 315";
  // line 322: ctu_synch_cl_dl u_ctu_ddr3_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 322, 5), nullptr)
      << "ctu_synch_cl_dl at line 322";
  // line 338: ctu_synch_jl_dl u_ctu_ddr0_iodll_rst_dl_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 338, 7), nullptr)
      << "ctu_synch_jl_dl at line 338";
  // line 348: ctu_synch_jl_dl u_ctu_ddr1_iodll_rst_dl_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 348, 7), nullptr)
      << "ctu_synch_jl_dl at line 348";
  // line 358: ctu_synch_jl_dl u_ctu_ddr2_iodll_rst_dl_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 358, 7), nullptr)
      << "ctu_synch_jl_dl at line 358";
  // line 368: ctu_synch_jl_dl u_ctu_ddr3_iodll_rst_dl_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 368, 7), nullptr)
      << "ctu_synch_jl_dl at line 368";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
