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
// Arguments: fpu_add_exp_dp.v.hlc
// Source: tests/UtdSV/fpu_add_exp_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuAddExpDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_add_exp_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuAddExpDpVTest, ReportsUnsupportedTypespec) {
  // line 213: clken_buf ckbuf_add_exp_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 213, 1), nullptr)
      << "clken_buf at line 213";
  // line 228: dffe_s #(11) i_a1stg_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 228, 1), nullptr)
      << "dffe_s at line 228";
  // line 240: dffe_s #(11) i_a1stg_in1a (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 240, 1), nullptr)
      << "dffe_s at line 240";
  // line 252: dffe_s #(11) i_a1stg_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 252, 1), nullptr)
      << "dffe_s at line 252";
  // line 264: dffe_s #(11) i_a1stg_in2a (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 264, 1), nullptr)
      << "dffe_s at line 264";
  // line 276: dffe_s #(13) i_a1stg_dp_sngop (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 276, 1), nullptr)
      << "dffe_s at line 276";
  // line 288: dffe_s #(13) i_a1stg_dp_sngopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 288, 1), nullptr)
      << "dffe_s at line 288";
  // line 300: dffe_s #(13) i_a1stg_dp_dblop (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 300, 1), nullptr)
      << "dffe_s at line 300";
  // line 312: dffe_s #(13) i_a1stg_dp_dblopa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 312, 1), nullptr)
      << "dffe_s at line 312";
  // line 324: dffe_s #(4) i_a1stg_op_7 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 324, 1), nullptr)
      << "dffe_s at line 324";
  // line 336: dffe_s #(11) i_a1stg_expadd3_in1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 336, 1), nullptr)
      << "dffe_s at line 336";
  // line 351: dffe_s #(11) i_a1stg_expadd3_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 351, 1), nullptr)
      << "dffe_s at line 351";
  // line 433: dffe_s #(12) i_a2stg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 433, 1), nullptr)
      << "dffe_s at line 433";
  // line 445: dffe_s #(13) i_a2stg_expa (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 445, 1), nullptr)
      << "dffe_s at line 445";
  // line 479: dffe_s #(13) i_a2stg_expadd2_in2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 479, 1), nullptr)
      << "dffe_s at line 479";
  // line 521: dffe_s #(13) i_a3stg_exp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 521, 1), nullptr)
      << "dffe_s at line 521";
  // line 553: dff_s #(13) i_a4stg_exp_pre1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 553, 1), nullptr)
      << "dff_s at line 553";
  // line 568: dff_s #(13) i_a4stg_exp_pre3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 568, 1), nullptr)
      << "dff_s at line 568";
  // line 586: dff_s #(13) i_a4stg_exp_pre2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 586, 1), nullptr)
      << "dff_s at line 586";
  // line 601: dff_s #(13) i_a4stg_exp_pre4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 601, 1), nullptr)
      << "dff_s at line 601";
  // line 612: dffe_s #(13) i_a4stg_exp2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 612, 1), nullptr)
      << "dffe_s at line 612";
  // line 675: dffe_s #(11) i_add_exp_out1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 675, 1), nullptr)
      << "dffe_s at line 675";
  // line 691: dffe_s #(11) i_add_exp_out2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 691, 1), nullptr)
      << "dffe_s at line 691";
  // line 706: dffe_s #(11) i_add_exp_out3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 706, 1), nullptr)
      << "dffe_s at line 706";
  // line 718: dffe_s #(11) i_add_exp_out4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_s"), 718, 1), nullptr)
      << "dffe_s at line 718";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
