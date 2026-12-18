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
// Arguments: ucb_bus_in.v.hlc
// Source: tests/UtdSV/ucb_bus_in.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UcbBusInVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ucb_bus_in.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UcbBusInVTest, ReportsUnsupportedTypespec) {
  // line 102: dffrle_ns #(1) vld_d1_ff (.din(vld),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 102, 4), nullptr)
      << "dffrle_ns at line 102";
  // line 108: dffe_ns #(UCB_BUS_WIDTH) data_d1_ff (.din(data),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 108, 4), nullptr)
      << "dffe_ns at line 108";
  // line 113: dffrl_ns #(1) stall_ff (.din(stall_a1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 113, 4), nullptr)
      << "dffrl_ns at line 113";
  // line 118: dffrl_ns #(1) stall_d1_ff (.din(stall),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 118, 4), nullptr)
      << "dffrl_ns at line 118";
  // line 136: dffrle_ns #(1) vld_buf0_ff (.din(vld_d1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 136, 4), nullptr)
      << "dffrle_ns at line 136";
  // line 142: dffe_ns #(UCB_BUS_WIDTH) data_buf0_ff (.din(data_d1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 142, 4), nullptr)
      << "dffe_ns at line 142";
  // line 148: dffrl_ns #(1) skid_buf1_en_ff (.din(skid_buf0_en),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 148, 4), nullptr)
      << "dffrl_ns at line 148";
  // line 153: dffrle_ns #(1) vld_buf1_ff (.din(vld_d1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 153, 4), nullptr)
      << "dffrle_ns at line 153";
  // line 159: dffe_ns #(UCB_BUS_WIDTH) data_buf1_ff (.din(data_d1),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 159, 4), nullptr)
      << "dffe_ns at line 159";
  // line 175: dffrl_ns #(1) skid_buf1_sel_ff (.din(skid_buf0_sel),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 175, 4), nullptr)
      << "dffrl_ns at line 175";
  // line 195: dffrle_ns #((REG_WIDTH+64)/UCB_BUS_WIDTH) indata_vec_ff (.din(indata_vec_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 195, 4), nullptr)
      << "dffrle_ns at line 195";
  // line 204: dffe_ns #(REG_WIDTH+64) indata_buf_ff (.din(indata_buf_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 204, 4), nullptr)
      << "dffe_ns at line 204";
  // line 210: dffrle_ns #(1) indata_vec0_d1_ff (.din(indata_vec[0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 210, 4), nullptr)
      << "dffrle_ns at line 210";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
