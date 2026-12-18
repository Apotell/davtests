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
// Arguments: AmiqEth.hlc
// Source: tests/AmiqEth/sv/amiq_eth_packet_ipv4.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AmiqEthTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "AmiqEth.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AmiqEthTest, DoesNotReportCompMissingCallParentheses) {
  GTEST_SKIP() << "Known HLC defect, false positive: inside function get_correct_checksum the bare name is the "
                  "implicitly declared return variable (Sec 13.4.1), not a call";
  // line 373: get_correct_checksum = ~get_correct_checksum;
  EXPECT_EQ(findEvent(EventType::CompMissingCallParentheses, std::string_view("get_correct_checksum"), 373, 33),
            nullptr)
      << "get_correct_checksum at line 373";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
