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
// Arguments: fpu_in_dp.v.hlc
// Source: tests/UtdSV/fpu_in_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuInDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_in_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuInDpVTest, ReportsUnsupportedTypespec) {
  // line 155: clken_buf ckbuf_in_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 155, 1), nullptr)
      << "clken_buf at line 155";
  // line 168: dff_s #(5) i_fp_id_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 168, 1), nullptr)
      << "dff_s at line 168";
  // line 179: dff_s #(8) i_fp_op_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 179, 1), nullptr)
      << "dff_s at line 179";
  // line 194: dff_s #(2) i_fp_fcc_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 194, 1), nullptr)
      << "dff_s at line 194";
  // line 205: dff_s #(2) i_fp_rnd_mode_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 205, 1), nullptr)
      << "dff_s at line 205";
  // line 216: dff_s #(64) i_fp_srca_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 216, 1), nullptr)
      << "dff_s at line 216";
  // line 246: dffe_s #(69) i_fp_srcb_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 246, 1), nullptr)
      << "dffe_s at line 246";
  // line 281: dff_s #(155) i_inq_din_d1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 281, 1), nullptr)
      << "dff_s at line 281";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
