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
// Arguments: BindStmt2.hlc
// Source: tests/BindStmt2/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompIllegalNetDataType: an input port without a port kind defaults to a net (Sec 23.2.2.3), and the
// data type of a net shall be a 4-state type (Sec 6.7.1); bit is 2-state.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BindStmt2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BindStmt2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BindStmt2Test, ReportsUnsupportedTypespec) {
  // line 18: output tlul_pkg::tl_d2h_t tl_d_o,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("tlul_pkg::tl_d2h_t"), 18, 10), nullptr)
      << "tlul_pkg::tl_d2h_t at line 18";
  // line 21: output tlul_pkg::tl_h2d_t tl_h_o,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("tlul_pkg::tl_h2d_t"), 21, 10), nullptr)
      << "tlul_pkg::tl_h2d_t at line 21";
  // line 25: output jtag_pkg::jtag_rsp_t jtag_rsp_o
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("jtag_pkg::jtag_rsp_t"), 25, 10), nullptr)
      << "jtag_pkg::jtag_rsp_t at line 25";
  // line 28: dm::dmi_req_t dmi_req;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dm::dmi_req_t"), 28, 3), nullptr)
      << "dm::dmi_req_t at line 28";
  // line 29: dm::dmi_resp_t dmi_rsp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dm::dmi_resp_t"), 29, 3), nullptr)
      << "dm::dmi_resp_t at line 29";
  // line 8: input lc_ctrl_pkg::lc_tx_t hw_debug_en_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_tx_t"), 8, 10), nullptr)
      << "lc_ctrl_pkg::lc_tx_t at line 8";
  // line 17: input tlul_pkg::tl_h2d_t tl_d_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("tlul_pkg::tl_h2d_t"), 17, 10), nullptr)
      << "tlul_pkg::tl_h2d_t at line 17";
  // line 22: input tlul_pkg::tl_d2h_t tl_h_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("tlul_pkg::tl_d2h_t"), 22, 10), nullptr)
      << "tlul_pkg::tl_d2h_t at line 22";
  // line 24: input jtag_pkg::jtag_req_t jtag_req_i,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("jtag_pkg::jtag_req_t"), 24, 10), nullptr)
      << "jtag_pkg::jtag_req_t at line 24";
}

TEST_F(BindStmt2Test, ReportsCompIllegalNetDataType) {
  // line 40: input bit clk_i,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("clk_i"), 40, 21), nullptr)
      << "clk_i at line 40";
  // line 41: input bit rst_ni,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("rst_ni"), 41, 21), nullptr)
      << "rst_ni at line 41";
  // line 44: input bit dmi_req_ready,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_req_ready"), 44, 21), nullptr)
      << "dmi_req_ready at line 44";
  // line 48: input bit dmi_rsp_valid,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_rsp_valid"), 48, 21), nullptr)
      << "dmi_rsp_valid at line 48";
  // line 50: input bit [31:0] dmi_rsp_data,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_rsp_data"), 50, 21), nullptr)
      << "dmi_rsp_data at line 50";
  // line 51: input bit [1:0] dmi_rsp_resp,
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, std::string_view("dmi_rsp_resp"), 51, 21), nullptr)
      << "dmi_rsp_resp at line 51";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
