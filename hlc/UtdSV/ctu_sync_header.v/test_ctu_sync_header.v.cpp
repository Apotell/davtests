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
// Arguments: ctu_sync_header.v.hlc
// Source: tests/UtdSV/ctu_sync_header.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuSyncHeaderVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_sync_header.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuSyncHeaderVTest, ReportsUnsupportedTypespec) {
  // line 79: dff_ns u_ctu_dram_tx_sync_dly1 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 79, 6), nullptr)
      << "dff_ns at line 79";
  // line 92: dff_ns u_ctu_jbus_tx_sync_dly1 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 92, 6), nullptr)
      << "dff_ns at line 92";
  // line 105: dff_ns u_ctu_jbus_rx_sync_dly1 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 105, 6), nullptr)
      << "dff_ns at line 105";
  // line 118: dff_ns u_ctu_dram_tx_sync_dly2 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 118, 6), nullptr)
      << "dff_ns at line 118";
  // line 131: dff_ns u_ctu_jbus_tx_sync_dly2 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 131, 6), nullptr)
      << "dff_ns at line 131";
  // line 144: dff_ns u_ctu_jbus_rx_sync_dly2 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 144, 6), nullptr)
      << "dff_ns at line 144";
  // line 157: dff_ns u_ctu_jbus_tx_sync_dly3 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 157, 6), nullptr)
      << "dff_ns at line 157";
  // line 170: dff_ns u_ctu_jbus_rx_sync_dly3 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 170, 6), nullptr)
      << "dff_ns at line 170";
  // line 197: cluster_header_sync u_ctu_cluster_header_sync (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cluster_header_sync"), 197, 1), nullptr)
      << "cluster_header_sync at line 197";
  // line 226: dffrl_async_ns #(3) u_pulse_cnt(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 226, 5), nullptr)
      << "dffrl_async_ns at line 226";
  // line 232: dffrl_async_ns u_filter_pulse(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 232, 5), nullptr)
      << "dffrl_async_ns at line 232";
  // line 247: dff_ns u_jbus_rx_sync (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 247, 7), nullptr)
      << "dff_ns at line 247";
  // line 262: dff_ns u_jbus_tx_sync (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 262, 7), nullptr)
      << "dff_ns at line 262";
  // line 277: dff_ns u_dram_tx_sync_early (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 277, 7), nullptr)
      << "dff_ns at line 277";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
