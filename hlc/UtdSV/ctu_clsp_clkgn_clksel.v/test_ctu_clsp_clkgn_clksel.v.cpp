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
// Arguments: ctu_clsp_clkgn_clksel.v.hlc
// Source: tests/UtdSV/ctu_clsp_clkgn_clksel.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspClkgnClkselVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_clkgn_clksel.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspClkgnClkselVTest, ReportsUnsupportedTypespec) {
  // line 81: ctu_and2 u_capture_l_gated (.a (jtag_clock_dr), .b(capture_l), .z(nstep_clock_dr));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_and2"), 81, 7), nullptr)
      << "ctu_and2 at line 81";
  // line 86: ctu_mux21 u_jtag_clock_mux_gated( .z(clock_dr), .s(testmode_l), .d0(jtag_clock_dr),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_mux21"), 86, 7), nullptr)
      << "ctu_mux21 at line 86";
  // line 91: ctu_clksel_async_synchronizer u_mult_sel_clk(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_clksel_async_synchronizer"), 91, 8),
            nullptr)
      << "ctu_clksel_async_synchronizer at line 91";
  // line 99: ctu_clksel_async_synchronizer u_byp_mult_sel_sync(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_clksel_async_synchronizer"), 99, 8),
            nullptr)
      << "ctu_clksel_async_synchronizer at line 99";
  // line 106: ctu_clksel_async_synchronizer u_bypclk_sync(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_clksel_async_synchronizer"), 106, 8),
            nullptr)
      << "ctu_clksel_async_synchronizer at line 106";
  // line 113: ctu_clksel_async_synchronizer u_tck_sync(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_clksel_async_synchronizer"), 113, 8),
            nullptr)
      << "ctu_clksel_async_synchronizer at line 113";
  // line 127: bw_u1_aoi22_4x u_clkout_gated ( .a1(bypclk_sync), .a2(divbypclk),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_aoi22_4x"), 127, 8), nullptr)
      << "bw_u1_aoi22_4x at line 127";
  // line 130: ctu_inv u_altclk_sync_l_gated (.z(altclk_sync_l_bar), .a(altclk_sync_l));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_inv"), 130, 8), nullptr)
      << "ctu_inv at line 130";
  // line 131: bw_u1_oai21_4x u_sysclk_sel_bar_gated (.a (altclk_sync_l_bar),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_oai21_4x"), 131, 8), nullptr)
      << "bw_u1_oai21_4x at line 131";
  // line 135: ctu_inv u_sysclk_sel_gated (.z(sysclk_sel), .a(sysclk_sel_bar));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_inv"), 135, 8), nullptr)
      << "ctu_inv at line 135";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
