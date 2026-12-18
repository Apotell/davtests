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
// Arguments: ctu_clsp_synch_dldg.v.hlc
// Source: tests/UtdSV/ctu_clsp_synch_dldg.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspSynchDldgVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_synch_dldg.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspSynchDldgVTest, ReportsUnsupportedTypespec) {
  // line 77: dffrl_async_ns u_start_clk_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 77, 6), nullptr)
      << "dffrl_async_ns at line 77";
  // line 83: dff_ns u_ctu_ddr0_dram_cken_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 83, 6), nullptr)
      << "dff_ns at line 83";
  // line 87: dff_ns u_ctu_ddr1_dram_cken_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 87, 6), nullptr)
      << "dff_ns at line 87";
  // line 91: dff_ns u_ctu_ddr2_dram_cken_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 91, 6), nullptr)
      << "dff_ns at line 91";
  // line 96: dff_ns u_ctu_ddr3_dram_cken_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 96, 6), nullptr)
      << "dff_ns at line 96";
  // line 101: dff_ns u_ctu_dram02_dram_cken_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 101, 6), nullptr)
      << "dff_ns at line 101";
  // line 106: dff_ns u_ctu_dram13_dram_cken_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 106, 6), nullptr)
      << "dff_ns at line 106";
  // line 111: dff_ns u_a_grst_dg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 111, 6), nullptr)
      << "dff_ns at line 111";
  // line 116: dff_ns u_a_dbginit_dl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 116, 6), nullptr)
      << "dff_ns at line 116";
  // line 121: dff_ns u_de_grst_dsync_edge_dl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 121, 6), nullptr)
      << "dff_ns at line 121";
  // line 126: dff_ns u_de_dbginit_dsync_edge_dl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 126, 6), nullptr)
      << "dff_ns at line 126";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
