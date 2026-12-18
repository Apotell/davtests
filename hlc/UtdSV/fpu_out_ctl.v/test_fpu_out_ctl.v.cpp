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
// Arguments: fpu_out_ctl.v.hlc
// Source: tests/UtdSV/fpu_out_ctl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuOutCtlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_out_ctl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuOutCtlVTest, ReportsUnsupportedTypespec) {
  // line 90: dffrl_async #(1) dffrl_out_ctl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async"), 90, 1), nullptr)
      << "dffrl_async at line 90";
  // line 117: dffre_s #(1) i_add_req (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 117, 1), nullptr)
      << "dffre_s at line 117";
  // line 156: dff_s #(8) i_fp_cpx_req_cq (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 156, 1), nullptr)
      << "dff_s at line 156";
  // line 176: dff_s #(2) i_req_thread (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 176, 1), nullptr)
      << "dff_s at line 176";
  // line 198: dff_s #(3) i_dest_rdy (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 198, 1), nullptr)
      << "dff_s at line 198";
  // line 209: dff_s i_add_dest_rdy (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 209, 1), nullptr)
      << "dff_s at line 209";
  // line 220: dff_s i_mul_dest_rdy (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 220, 1), nullptr)
      << "dff_s at line 220";
  // line 231: dff_s i_div_dest_rdy (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 231, 1), nullptr)
      << "dff_s at line 231";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
