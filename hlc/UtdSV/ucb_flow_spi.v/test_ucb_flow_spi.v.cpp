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
// Arguments: ucb_flow_spi.v.hlc
// Source: tests/UtdSV/ucb_flow_spi.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UcbFlowSpiVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ucb_flow_spi.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UcbFlowSpiVTest, ReportsUnsupportedTypespec) {
  // line 186: ucb_bus_in #(IOB_UCB_WIDTH,64) ucb_bus_in (.rst_l(rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ucb_bus_in"), 186, 4), nullptr)
      << "ucb_bus_in at line 186";
  // line 223: dff_ns #(`UCB_BUF_DEPTH) buf_head_ff (.din(buf_head_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 223, 4), nullptr)
      << "dff_ns at line 223";
  // line 236: dff_ns #(`UCB_BUF_DEPTH) buf_tail_ff (.din(buf_tail_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 236, 4), nullptr)
      << "dff_ns at line 236";
  // line 243: dffrle_ns #(1) buf_full_ff (.din(buf_full_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 243, 4), nullptr)
      << "dffrle_ns at line 243";
  // line 252: dffe_ns #(1) buf_empty_ff (.din(buf_empty_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 252, 4), nullptr)
      << "dffe_ns at line 252";
  // line 269: dffe_ns #(`UCB_BUF_WIDTH) buf0_ff (.din(req_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 269, 4), nullptr)
      << "dffe_ns at line 269";
  // line 275: dffe_ns #(`UCB_BUF_WIDTH) buf1_ff (.din(req_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 275, 4), nullptr)
      << "dffe_ns at line 275";
  // line 311: dffrl_ns #(1) ack_buf_vld_ff (.din(ack_buf_vld_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 311, 4), nullptr)
      << "dffrl_ns at line 311";
  // line 316: dffe_ns #(1) ack_buf_is_nack_ff (.din(rd_nack_vld|ifill_nack_vld),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 316, 4), nullptr)
      << "dffe_ns at line 316";
  // line 321: dffe_ns #(1) ack_buf_is_data128_ff (.din(data128),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 321, 4), nullptr)
      << "dffe_ns at line 321";
  // line 336: dffe_ns #(REG_WIDTH+`UCB_BUF_HI-`UCB_PKT_LO+1) ack_buf_ff (.din(ack_buf_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 336, 4), nullptr)
      << "dffe_ns at line 336";
  // line 359: dffrl_ns #(1) int_buf_vld_ff (.din(int_buf_vld_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 359, 4), nullptr)
      << "dffrl_ns at line 359";
  // line 370: dffe_ns #(`UCB_INT_VEC_HI-`UCB_PKT_LO+1) int_buf_ff (.din(int_buf_in),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 370, 4), nullptr)
      << "dffe_ns at line 370";
  // line 384: dffrle_ns #(1) int_last_rd_ff (.din(int_buf_rd),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 384, 4), nullptr)
      << "dffrle_ns at line 384";
  // line 416: ucb_bus_out #(UCB_IOB_WIDTH, REG_WIDTH) ucb_bus_out (.rst_l(rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ucb_bus_out"), 416, 4), nullptr)
      << "ucb_bus_out at line 416";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
