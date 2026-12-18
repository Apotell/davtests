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
// Arguments: ucb_flow_jbi.v.hlc
// Source: tests/UtdSV/ucb_flow_jbi.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UcbFlowJbiVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ucb_flow_jbi.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UcbFlowJbiVTest, ReportsUnsupportedTypespec) {
  // line 180: ucb_bus_in #(IOB_UCB_WIDTH,64) ucb_bus_in (.rst_l(rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ucb_bus_in"), 180, 4), nullptr)
      << "ucb_bus_in at line 180";
  // line 213: dff_ns #(`UCB_BUF_DEPTH) buf_head_ff (.din(buf_head_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 213, 4), nullptr)
      << "dff_ns at line 213";
  // line 225: dff_ns #(`UCB_BUF_DEPTH) buf_tail_ff (.din(buf_tail_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 225, 4), nullptr)
      << "dff_ns at line 225";
  // line 232: dffrle_ns #(1) buf_full_ff (.din(buf_full_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 232, 4), nullptr)
      << "dffrle_ns at line 232";
  // line 241: dffe_ns #(1) buf_empty_ff (.din(buf_empty_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 241, 4), nullptr)
      << "dffe_ns at line 241";
  // line 257: dffe_ns #(`UCB_BUF_WIDTH) buf0_ff (.din(req_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 257, 4), nullptr)
      << "dffe_ns at line 257";
  // line 263: dffe_ns #(`UCB_BUF_WIDTH) buf1_ff (.din(req_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 263, 4), nullptr)
      << "dffe_ns at line 263";
  // line 297: dffrl_ns #(1) ack_buf_vld_ff (.din(ack_buf_vld_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 297, 4), nullptr)
      << "dffrl_ns at line 297";
  // line 302: dffe_ns #(1) ack_buf_is_nack_ff (.din(rd_nack_vld),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 302, 4), nullptr)
      << "dffe_ns at line 302";
  // line 307: dffe_ns #(1) ack_buf_is_data128_ff (.din(data128),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 307, 4), nullptr)
      << "dffe_ns at line 307";
  // line 321: dffe_ns #(REG_WIDTH+`UCB_BUF_HI-`UCB_PKT_LO+1) ack_buf_ff (.din(ack_buf_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 321, 4), nullptr)
      << "dffe_ns at line 321";
  // line 344: dffrl_ns #(1) int_buf_vld_ff (.din(int_buf_vld_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 344, 4), nullptr)
      << "dffrl_ns at line 344";
  // line 355: dffe_ns #(`UCB_INT_VEC_HI-`UCB_PKT_LO+1) int_buf_ff (.din(int_buf_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 355, 4), nullptr)
      << "dffe_ns at line 355";
  // line 369: dffrle_ns #(1) int_last_rd_ff (.din(int_buf_rd),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 369, 4), nullptr)
      << "dffrle_ns at line 369";
  // line 401: ucb_bus_out #(UCB_IOB_WIDTH, REG_WIDTH) ucb_bus_out (.rst_l(rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ucb_bus_out"), 401, 4), nullptr)
      << "ucb_bus_out at line 401";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
