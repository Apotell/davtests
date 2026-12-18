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
// Arguments: sctag_dir_in.v.hlc
// Source: tests/UtdSV/sctag_dir_in.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagDirInVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_dir_in.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagDirInVTest, ReportsUnsupportedTypespec) {
  // line 53: clken_buf clk_buf (.clk(clk_en), .rclk(rclk), .enb_l(sehold), .tmb_l(~se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 53, 1), nullptr)
      << "clken_buf at line 53";
  // line 56: dff_s #(33) ff_lkup_wr_data_c5 // Use an 8X flop. no buffer following the flop.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 56, 1), nullptr) << "dff_s at line 56";
  // line 66: mux2ds #(32) mux_rddata_out_c5(.dout (rddata_out_c5[31:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 66, 1), nullptr)
      << "mux2ds at line 66";
  // line 70: dff_s #(32) ff_rddata_out_c6 // Use an 16X buffer following a 1X mx flop.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 70, 1), nullptr) << "dff_s at line 70";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
