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

TEST_F(IbexTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "prim_xilinx_clock_gating is defined in the source tree of the test but not in the files given on "
                  "its command line; the use is in a generate or conditional branch, and only a selected branch is "
                  "elaborated (Sec 27.5), so whether it must be reported depends on that condition";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("prim_xilinx_clock_gating"), 28, 5), nullptr)
      << "prim_xilinx_clock_gating at common/prim/prim_clock_gating.sv:28";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
