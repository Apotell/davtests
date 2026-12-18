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
// Arguments: ctu_clsp_cmpgif.v.hlc
// Source: tests/UtdSV/ctu_clsp_cmpgif.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspCmpgifVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_cmpgif.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspCmpgifVTest, ReportsUnsupportedTypespec) {
  // line 139: dffrl_async_ns u_start_clk_cg(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 139, 4), nullptr)
      << "dffrl_async_ns at line 139";
  // line 145: dffrl_async_ns u_cmp_grst_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 145, 4), nullptr)
      << "dffrl_async_ns at line 145";
  // line 151: dffrl_async_ns u_cmp_dbginit_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 151, 4), nullptr)
      << "dffrl_async_ns at line 151";
  // line 157: dffrl_async_ns u_ctu_dram_rx_sync_cl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 157, 4), nullptr)
      << "dffrl_async_ns at line 157";
  // line 163: dffrl_async_ns u_ctu_dram_tx_sync_cl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 163, 4), nullptr)
      << "dffrl_async_ns at line 163";
  // line 169: dffrl_async_ns u_ctu_jbus_rx_sync_cl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 169, 4), nullptr)
      << "dffrl_async_ns at line 169";
  // line 175: dffrl_async_ns u_ctu_jbus_tx_sync_cl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 175, 4), nullptr)
      << "dffrl_async_ns at line 175";
  // line 182: dffrl_async_ns u_ctu_sparc0_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 182, 4), nullptr)
      << "dffrl_async_ns at line 182";
  // line 187: dffrl_async_ns u_ctu_sparc1_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 187, 4), nullptr)
      << "dffrl_async_ns at line 187";
  // line 192: dffrl_async_ns u_ctu_sparc2_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 192, 4), nullptr)
      << "dffrl_async_ns at line 192";
  // line 197: dffrl_async_ns u_ctu_sparc3_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 197, 4), nullptr)
      << "dffrl_async_ns at line 197";
  // line 202: dffrl_async_ns u_ctu_sparc4_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 202, 4), nullptr)
      << "dffrl_async_ns at line 202";
  // line 207: dffrl_async_ns u_ctu_sparc5_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 207, 4), nullptr)
      << "dffrl_async_ns at line 207";
  // line 212: dffrl_async_ns u_ctu_sparc6_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 212, 4), nullptr)
      << "dffrl_async_ns at line 212";
  // line 217: dffrl_async_ns u_ctu_sparc7_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 217, 4), nullptr)
      << "dffrl_async_ns at line 217";
  // line 223: dffrl_async_ns u_ctu_scdata0_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 223, 4), nullptr)
      << "dffrl_async_ns at line 223";
  // line 228: dffrl_async_ns u_ctu_scdata1_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 228, 4), nullptr)
      << "dffrl_async_ns at line 228";
  // line 233: dffrl_async_ns u_ctu_scdata2_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 233, 4), nullptr)
      << "dffrl_async_ns at line 233";
  // line 238: dffrl_async_ns u_ctu_scdata3_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 238, 4), nullptr)
      << "dffrl_async_ns at line 238";
  // line 244: dffrl_async_ns u_ctu_sctag0_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 244, 4), nullptr)
      << "dffrl_async_ns at line 244";
  // line 249: dffrl_async_ns u_ctu_sctag1_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 249, 4), nullptr)
      << "dffrl_async_ns at line 249";
  // line 254: dffrl_async_ns u_ctu_sctag2_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 254, 4), nullptr)
      << "dffrl_async_ns at line 254";
  // line 259: dffrl_async_ns u_ctu_sctag3_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 259, 4), nullptr)
      << "dffrl_async_ns at line 259";
  // line 265: dffrl_async_ns u_ctu_ccx_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 265, 4), nullptr)
      << "dffrl_async_ns at line 265";
  // line 270: dffrl_async_ns u_ctu_fpu_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 270, 4), nullptr)
      << "dffrl_async_ns at line 270";
  // line 275: dffrl_async_ns u_ctu_iob_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 275, 4), nullptr)
      << "dffrl_async_ns at line 275";
  // line 280: dffrl_async_ns u_ctu_jbi_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 280, 4), nullptr)
      << "dffrl_async_ns at line 280";
  // line 285: dffrl_async_ns u_ctu_dram02_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 285, 4), nullptr)
      << "dffrl_async_ns at line 285";
  // line 290: dffrl_async_ns u_ctu_dram13_cmp_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 290, 4), nullptr)
      << "dffrl_async_ns at line 290";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
