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
// Arguments: cluster_header_dup.v.hlc
// Source: tests/UtdSV/cluster_header_dup.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClusterHeaderDupVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cluster_header_dup.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClusterHeaderDupVTest, ReportsUnsupportedTypespec) {
  // line 53: bw_u1_soffasr_2x sync_cluster_master ( // no scan hook-up
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_soffasr_2x"), 53, 4), nullptr)
      << "bw_u1_soffasr_2x at line 53";
  // line 65: bw_clk_cclk_scanlasr_2x sync_cluster_slave ( // use scan lock-up latch
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cclk_scanlasr_2x"), 65, 4), nullptr)
      << "bw_clk_cclk_scanlasr_2x at line 65";
  // line 79: synchronizer_asr rst_repeater (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("synchronizer_asr"), 79, 4), nullptr)
      << "synchronizer_asr at line 79";
  // line 90: synchronizer_asr_dup dbginit_repeater (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("synchronizer_asr_dup"), 90, 4), nullptr)
      << "synchronizer_asr_dup at line 90";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
