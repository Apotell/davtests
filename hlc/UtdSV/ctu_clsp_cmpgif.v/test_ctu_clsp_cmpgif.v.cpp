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
  // Sampled: 24 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
