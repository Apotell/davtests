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
// Arguments: ff_jbi_sc0_2.v.hlc
// Source: tests/UtdSV/ff_jbi_sc0_2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FfJbiSc02VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ff_jbi_sc0_2.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FfJbiSc02VTest, ReportsUnsupportedTypespec) {
  // line 64: bw_u1_scanlg_2x so_lockup(.so(so), .sd(int_scanout), .ck(rclk), .se(se));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_u1_scanlg_2x"), 64, 4), nullptr)
      << "bw_u1_scanlg_2x at line 64";
  // line 68: dff_s #(32) ff_flop_row0 (.q(jbi_sctag_req_d1[31:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 68, 4), nullptr) << "dff_s at line 68";
  // line 72: dff_s #(32) ff_flop_row1 (.q(scbuf_jbi_data_d1[31:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 72, 4), nullptr) << "dff_s at line 72";
  // line 76: dff_s #(13) ff_flop_row2 (.q({ jbi_scbuf_ecc_d1[6:0],
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 76, 4), nullptr) << "dff_s at line 76";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
