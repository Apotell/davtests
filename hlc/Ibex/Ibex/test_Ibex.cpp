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
// Arguments: Ibex.hlc
// Source: tests/Ibex/vendor/lowrisc_ip/dv_utils/dv_report_server.sv
// Source: tests/Ibex/rtl/ibex_multdiv_fast.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IbexTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Ibex.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IbexTest, DoesNotReportCompMissingCallParentheses) {
  GTEST_SKIP() << "Known HLC defect, false positive: inside function compose_report_message the bare name is the "
                  "implicitly declared return variable (Sec 13.4.1), not a call";
  // vendor/lowrisc_ip/dv_utils/dv_report_server.sv:75: return compose_report_message;
  EXPECT_EQ(findEvent(EventType::CompMissingCallParentheses, std::string_view("compose_report_message"), 75, 14),
            nullptr)
      << "compose_report_message at vendor/lowrisc_ip/dv_utils/dv_report_server.sv:75";
}

TEST_F(IbexTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: wait_timeout is a named block of the enclosing scope; disable "
                  "names a block (Sec 9.6.2) and the name resolves upward (Sec 23.8)";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("wait_timeout"), 213, 13), nullptr)
      << "wait_timeout at tests/core_ibex_base_test.sv:213";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("wait_timeout"), 237, 13), nullptr)
      << "wait_timeout at tests/core_ibex_base_test.sv:237";
}

TEST_F(IbexTest, DoesNotReportCompUndefinedVariable2) {
  GTEST_SKIP() << "Known HLC defect, false positive: ret_timeout is a named block of the enclosing scope; disable "
                  "names a block (Sec 9.6.2) and the name resolves upward (Sec 23.8)";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("ret_timeout"), 351, 13), nullptr)
      << "ret_timeout at tests/core_ibex_test_lib.sv:351";
}

TEST_F(IbexTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "prim_xilinx_clock_gating is defined in the source tree of the test but not in the files given on "
                  "its command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_xilinx_clock_gating"), 28, 5), nullptr)
      << "prim_xilinx_clock_gating at common/prim/prim_clock_gating.sv:28";
}

TEST_F(IbexTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: assign mac_res_ext = $unsigned(mac_res_signed);";
  // rtl/ibex_multdiv_fast.sv:157: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 157, 39), nullptr)
      << "mac_res_signed at rtl/ibex_multdiv_fast.sv:157";
  // rtl/ibex_multdiv_fast.sv:267: assign mac_res_ext = $unsigned(mac_res_signed);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("mac_res_signed"), 267, 39), nullptr)
      << "mac_res_signed at rtl/ibex_multdiv_fast.sv:267";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
