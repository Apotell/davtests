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
// Arguments: i2c_fctrl.v.hlc
// Source: tests/UtdSV/i2c_fctrl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class I2cFctrlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "i2c_fctrl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(I2cFctrlVTest, ReportsUnsupportedTypespec) {
  // line 145: dffrl_ns #(`IOB_CPU_WIDTH) cpx_iob_grant_ff (.din(cpx_iob_grant_cx2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 145, 4), nullptr)
      << "dffrl_ns at line 145";
  // line 155: i2c_cpx_cnt count0 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 155, 4), nullptr)
      << "i2c_cpx_cnt at line 155";
  // line 162: i2c_cpx_cnt count1 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 162, 4), nullptr)
      << "i2c_cpx_cnt at line 162";
  // line 169: i2c_cpx_cnt count2 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 169, 4), nullptr)
      << "i2c_cpx_cnt at line 169";
  // line 176: i2c_cpx_cnt count3 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 176, 4), nullptr)
      << "i2c_cpx_cnt at line 176";
  // line 183: i2c_cpx_cnt count4 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 183, 4), nullptr)
      << "i2c_cpx_cnt at line 183";
  // line 190: i2c_cpx_cnt count5 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 190, 4), nullptr)
      << "i2c_cpx_cnt at line 190";
  // line 197: i2c_cpx_cnt count6 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 197, 4), nullptr)
      << "i2c_cpx_cnt at line 197";
  // line 204: i2c_cpx_cnt count7 (.rst_l(cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("i2c_cpx_cnt"), 204, 4), nullptr)
      << "i2c_cpx_cnt at line 204";
  // line 249: dffrle_ns #(`IOB_INT_BUF_INDEX+1) int_buf_tail_ff (.din(int_buf_tail_plus),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 249, 4), nullptr)
      << "dffrle_ns at line 249";
  // line 266: dffrl_ns #(`IOB_INT_BUF_INDEX+1) int_buf_head_prev_ff (.din(int_buf_head),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 266, 4), nullptr)
      << "dffrl_ns at line 266";
  // line 277: dff_ns #(1) int_buf_empty_prev_ff (.din(int_buf_empty|~cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 277, 4), nullptr)
      << "dff_ns at line 277";
  // line 290: dffrl_ns #(1) int_buf_vld_ff (.din(int_buf_vld_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 290, 4), nullptr)
      << "dffrl_ns at line 290";
  // line 300: dffrl_ns #(`IOB_IO_BUF_INDEX+1) io_buf_head_prev_ff (.din(io_buf_head),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 300, 4), nullptr)
      << "dffrl_ns at line 300";
  // line 309: dffrle_ns #(`IOB_IO_BUF_INDEX+1) io_buf_head_f_ff (.din(io_buf_head),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 309, 4), nullptr)
      << "dffrle_ns at line 309";
  // line 317: dffrle_ns #(`IOB_IO_BUF_INDEX+1) io_buf_tail_ff (.din(io_buf_tail_s),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 317, 4), nullptr)
      << "dffrle_ns at line 317";
  // line 326: dff_ns #(1) io_buf_empty_prev_ff (.din(io_buf_empty|~cpu_rst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 326, 4), nullptr)
      << "dff_ns at line 326";
  // line 339: dffrl_ns #(1) io_buf_vld_ff (.din(io_buf_vld_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 339, 4), nullptr)
      << "dffrl_ns at line 339";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
