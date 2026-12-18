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
// Arguments: fpu_mul_exp_dp.v.hlc
// Source: tests/UtdSV/fpu_mul_exp_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuMulExpDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_mul_exp_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuMulExpDpVTest, ReportsUnsupportedTypespec) {
  // line 148: clken_buf ckbuf_mul_exp_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 148, 1), nullptr)
      << "clken_buf at line 148";
  // line 161: dffe_s #(11) i_m1stg_exp_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 161, 1), nullptr)
      << "dffe_s at line 161";
  // line 173: dffe_s #(11) i_m1stg_exp_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 173, 1), nullptr)
      << "dffe_s at line 173";
  // line 219: dffe_s #(13) i_m2stg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 219, 1), nullptr)
      << "dffe_s at line 219";
  // line 250: dffe_s #(13) i_m3astg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 250, 1), nullptr)
      << "dffe_s at line 250";
  // line 271: dffe_s #(13) i_m3bstg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 271, 1), nullptr)
      << "dffe_s at line 271";
  // line 292: dffe_s #(13) i_m3stg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 292, 1), nullptr)
      << "dffe_s at line 292";
  // line 304: dffe_s #(13) i_m3stg_expa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 304, 1), nullptr)
      << "dffe_s at line 304";
  // line 335: dffe_s #(13) i_m4stg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 335, 1), nullptr)
      << "dffe_s at line 335";
  // line 370: dff_s #(13) i_m5stg_exp_pre1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 370, 1), nullptr)
      << "dff_s at line 370";
  // line 392: dff_s #(13) i_m5stg_exp_pre2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 392, 1), nullptr)
      << "dff_s at line 392";
  // line 406: dff_s #(13) i_m5stg_exp_pre3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 406, 1), nullptr)
      << "dff_s at line 406";
  // line 426: dff_s #(5) i_m5stg_inc_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 426, 1), nullptr)
      << "dff_s at line 426";
  // line 476: dffe_s #(11) i_mul_exp_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 476, 1), nullptr)
      << "dffe_s at line 476";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
