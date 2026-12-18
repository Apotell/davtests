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
// Arguments: spu_lsurpt1.v.hlc
// Source: tests/UtdSV/spu_lsurpt1.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SpuLsurpt1VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "spu_lsurpt1.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpuLsurpt1VTest, ReportsUnsupportedTypespec) {
  // line 149: dffe_s #(121) pcx_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 149, 1), nullptr)
      << "dffe_s at line 149";
  // line 160: dffe_s #(2) pcx_7170_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 160, 1), nullptr)
      << "dffe_s at line 160";
  // line 166: dp_mux2es #(2) pcx_7170_mx (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_mux2es"), 166, 1), nullptr)
      << "dp_mux2es at line 166";
  // line 181: dff_s #(64) ldxa_data_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 181, 1), nullptr)
      << "dff_s at line 181";
  // line 187: dff_s #(2) ldxa_tid_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 187, 1), nullptr)
      << "dff_s at line 187";
  // line 196: dffr_s #(1) ldxa_vld_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 196, 1), nullptr)
      << "dffr_s at line 196";
  // line 203: dffr_s #(1) illgl_va_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 203, 1), nullptr)
      << "dffr_s at line 203";
  // line 214: dff_s #(64) exu_rs3_data_e_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 214, 1), nullptr)
      << "dff_s at line 214";
  // line 220: dff_s #(64) spu_rs3_data_m_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 220, 1), nullptr)
      << "dff_s at line 220";
  // line 226: dff_s #(64) spu_rs3_data_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 226, 1), nullptr)
      << "dff_s at line 226";
  // line 238: dff_s #(4) lsu_spu_stb_empty_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 238, 1), nullptr)
      << "dff_s at line 238";
  // line 259: dff_s #(2) spu_ifu_ttype_tid_w2_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
  // line 265: dff_s #(1) spu_lsu_unc_error_w2_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 265, 1), nullptr)
      << "dff_s at line 265";
  // line 270: dff_s #(2) spu_lsu_stxa_ack_tid_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 270, 1), nullptr)
      << "dff_s at line 270";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
