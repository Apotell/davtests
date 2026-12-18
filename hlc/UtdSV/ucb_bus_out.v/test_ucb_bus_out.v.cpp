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
// Arguments: ucb_bus_out.v.hlc
// Source: tests/UtdSV/ucb_bus_out.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UcbBusOutVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ucb_bus_out.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UcbBusOutVTest, ReportsUnsupportedTypespec) {
  // line 88: dffrl_ns #(1) stall_d1_ff (.din(stall),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 88, 4), nullptr)
      << "dffrl_ns at line 88";
  // line 108: dffrl_ns #((REG_WIDTH+64)/UCB_BUS_WIDTH) outdata_vec_ff (.din(outdata_vec_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 108, 4), nullptr)
      << "dffrl_ns at line 108";
  // line 117: dff_ns #(REG_WIDTH+64) outdata_buf_ff (.din(outdata_buf_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 117, 4), nullptr)
      << "dff_ns at line 117";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
