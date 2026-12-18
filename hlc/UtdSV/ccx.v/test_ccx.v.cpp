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
// Arguments: ccx.v.hlc
// Source: tests/UtdSV/ccx.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CcxVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ccx.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CcxVTest, ReportsUnsupportedTypespec) {
  // line 301: bw_clk_cl_ccx_cmp ccx_hdr(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_ccx_cmp"), 301, 5), nullptr)
      << "bw_clk_cl_ccx_cmp at line 301";
  // line 344: test_stub_scan ccx_test_stub(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("test_stub_scan"), 344, 6), nullptr)
      << "test_stub_scan at line 344";
  // line 383: cpx cpx (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx"), 383, 4), nullptr) << "cpx at line 383";
  // line 468: pcx pcx (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx"), 468, 4), nullptr) << "pcx at line 468";
  // line 568: ccx_global_int_buf buf_global_top1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 568, 3), nullptr)
      << "ccx_global_int_buf at line 568";
  // line 588: ccx_global_int_buf buf_global_top2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 588, 3), nullptr)
      << "ccx_global_int_buf at line 588";
  // line 597: ccx_global_int_buf buf_global_top3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 597, 3), nullptr)
      << "ccx_global_int_buf at line 597";
  // line 606: ccx_global_int_buf buf_global_top4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 606, 3), nullptr)
      << "ccx_global_int_buf at line 606";
  // line 615: ccx_global_int_buf buf_global_top5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 615, 3), nullptr)
      << "ccx_global_int_buf at line 615";
  // line 634: ccx_global_int_buf buf_global_bottom1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 634, 3), nullptr)
      << "ccx_global_int_buf at line 634";
  // line 654: ccx_global_int_buf buf_global_bottom2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 654, 3), nullptr)
      << "ccx_global_int_buf at line 654";
  // line 663: ccx_global_int_buf buf_global_bottom3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 663, 3), nullptr)
      << "ccx_global_int_buf at line 663";
  // line 672: ccx_global_int_buf buf_global_bottom4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 672, 3), nullptr)
      << "ccx_global_int_buf at line 672";
  // line 681: ccx_global_int_buf buf_global_bottom5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 681, 3), nullptr)
      << "ccx_global_int_buf at line 681";
  // line 701: ccx_global_int_buf buf_global_middle0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 701, 3), nullptr)
      << "ccx_global_int_buf at line 701";
  // line 721: ccx_global_int_buf buf_global_middle1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 721, 3), nullptr)
      << "ccx_global_int_buf at line 721";
  // line 730: ccx_global_int_buf buf_global_middle2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 730, 3), nullptr)
      << "ccx_global_int_buf at line 730";
  // line 739: ccx_global_int_buf buf_global_middle3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 739, 3), nullptr)
      << "ccx_global_int_buf at line 739";
  // line 748: ccx_global_int_buf buf_global_middle4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 748, 3), nullptr)
      << "ccx_global_int_buf at line 748";
  // line 757: ccx_global_int_buf buf_global_middle5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 757, 3), nullptr)
      << "ccx_global_int_buf at line 757";
  // line 777: ccx_global_int_buf buf_global_middle6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_global_int_buf"), 777, 3), nullptr)
      << "ccx_global_int_buf at line 777";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
