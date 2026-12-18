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
// Arguments: YosysEth.hlc
// Source: tests/YosysEth/udp_complete_64_top.v
//
// PpCannotOpenIncludeFile: the file named by `include is found neither relative to the including file
// nor in the include directories given on the command line (Sec 22.4).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysEthTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysEth.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysEthTest, ReportsPpCannotOpenIncludeFile) {
  // line 317: `include "verilog-ethernet/rtl/udp_complete_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/udp_complete_64.v"), 317, 1),
      nullptr)
      << "verilog-ethernet/rtl/udp_complete_64.v at line 317";
  // line 318: `include "verilog-ethernet/rtl/udp_64.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/udp_64.v"), 318, 1),
            nullptr)
      << "verilog-ethernet/rtl/udp_64.v at line 318";
  // line 319: `include "verilog-ethernet/rtl/ip_complete_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/ip_complete_64.v"), 319, 1),
      nullptr)
      << "verilog-ethernet/rtl/ip_complete_64.v at line 319";
  // line 320: `include "verilog-ethernet/rtl/ip_arb_mux.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/ip_arb_mux.v"), 320, 1),
      nullptr)
      << "verilog-ethernet/rtl/ip_arb_mux.v at line 320";
  // line 321: `include "verilog-ethernet/rtl/../lib/axis/rtl/arbiter.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile,
                      std::string_view("verilog-ethernet/rtl/../lib/axis/rtl/arbiter.v"), 321, 1),
            nullptr)
      << "verilog-ethernet/rtl/../lib/axis/rtl/arbiter.v at line 321";
  // line 322: `include "verilog-ethernet/rtl/arp_64.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/arp_64.v"), 322, 1),
            nullptr)
      << "verilog-ethernet/rtl/arp_64.v at line 322";
  // line 323: `include "verilog-ethernet/rtl/ip_64.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/ip_64.v"), 323, 1),
            nullptr)
      << "verilog-ethernet/rtl/ip_64.v at line 323";
  // line 324: `include "verilog-ethernet/rtl/eth_arb_mux.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/eth_arb_mux.v"), 324, 1),
      nullptr)
      << "verilog-ethernet/rtl/eth_arb_mux.v at line 324";
  // line 325: `include "verilog-ethernet/rtl/udp_checksum_gen_64.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile,
                      std::string_view("verilog-ethernet/rtl/udp_checksum_gen_64.v"), 325, 1),
            nullptr)
      << "verilog-ethernet/rtl/udp_checksum_gen_64.v at line 325";
  // line 326: `include "verilog-ethernet/rtl/udp_ip_tx_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/udp_ip_tx_64.v"), 326, 1),
      nullptr)
      << "verilog-ethernet/rtl/udp_ip_tx_64.v at line 326";
  // line 327: `include "verilog-ethernet/rtl/udp_ip_rx_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/udp_ip_rx_64.v"), 327, 1),
      nullptr)
      << "verilog-ethernet/rtl/udp_ip_rx_64.v at line 327";
  // line 328: `include "verilog-ethernet/lib/axis/rtl/axis_fifo.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/lib/axis/rtl/axis_fifo.v"),
                      328, 1),
            nullptr)
      << "verilog-ethernet/lib/axis/rtl/axis_fifo.v at line 328";
  // line 329: `include "verilog-ethernet/rtl/ip_eth_tx_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/ip_eth_tx_64.v"), 329, 1),
      nullptr)
      << "verilog-ethernet/rtl/ip_eth_tx_64.v at line 329";
  // line 330: `include "verilog-ethernet/rtl/ip_eth_rx_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/ip_eth_rx_64.v"), 330, 1),
      nullptr)
      << "verilog-ethernet/rtl/ip_eth_rx_64.v at line 330";
  // line 331: `include "verilog-ethernet/rtl/arp_cache.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/arp_cache.v"), 331, 1),
            nullptr)
      << "verilog-ethernet/rtl/arp_cache.v at line 331";
  // line 332: `include "verilog-ethernet/rtl/arp_eth_tx_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/arp_eth_tx_64.v"), 332, 1),
      nullptr)
      << "verilog-ethernet/rtl/arp_eth_tx_64.v at line 332";
  // line 333: `include "verilog-ethernet/rtl/arp_eth_rx_64.v"
  EXPECT_NE(
      findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/arp_eth_rx_64.v"), 333, 1),
      nullptr)
      << "verilog-ethernet/rtl/arp_eth_rx_64.v at line 333";
  // line 334: `include "verilog-ethernet/lib/axis/rtl/priority_encoder.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile,
                      std::string_view("verilog-ethernet/lib/axis/rtl/priority_encoder.v"), 334, 1),
            nullptr)
      << "verilog-ethernet/lib/axis/rtl/priority_encoder.v at line 334";
  // line 335: `include "verilog-ethernet/rtl/lfsr.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilog-ethernet/rtl/lfsr.v"), 335, 1),
            nullptr)
      << "verilog-ethernet/rtl/lfsr.v at line 335";
}

TEST_F(YosysEthTest, ReportsUnsupportedTypespec) {
  // line 170: udp_complete_64 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("udp_complete_64"), 170, 1), nullptr)
      << "udp_complete_64 at line 170";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
