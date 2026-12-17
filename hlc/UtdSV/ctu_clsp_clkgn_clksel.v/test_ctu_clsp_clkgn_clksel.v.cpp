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
  // Sampled: 5 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
