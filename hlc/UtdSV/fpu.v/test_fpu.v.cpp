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
// Arguments: fpu.v.hlc
// Source: tests/UtdSV/fpu.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuVTest, ReportsUnsupportedTypespec) {
  // line 268: fpu_in fpu_in (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_in"), 268, 1), nullptr)
      << "fpu_in at line 268";
  // line 328: bw_r_rf16x160 i_fpu_inq_sram (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 328, 1), nullptr)
      << "bw_r_rf16x160 at line 328";
  // line 350: fpu_add fpu_add (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_add"), 350, 1), nullptr)
      << "fpu_add at line 350";
  // line 395: fpu_mul fpu_mul (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_mul"), 395, 1), nullptr)
      << "fpu_mul at line 395";
  // line 438: fpu_div fpu_div (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_div"), 438, 1), nullptr)
      << "fpu_div at line 438";
  // line 479: fpu_out fpu_out (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_out"), 479, 1), nullptr)
      << "fpu_out at line 479";
  // line 530: test_stub_scan test_stub (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("test_stub_scan"), 530, 1), nullptr)
      << "test_stub_scan at line 530";
  // line 562: bw_clk_cl_fpu_cmp cluster_header (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_fpu_cmp"), 562, 1), nullptr)
      << "bw_clk_cl_fpu_cmp at line 562";
  // line 585: fpu_rptr_groups fpu_rptr_groups (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_rptr_groups"), 585, 1), nullptr)
      << "fpu_rptr_groups at line 585";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
