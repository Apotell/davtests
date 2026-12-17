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
// Arguments: ctu_clsp_synch_jldl.v.hlc
// Source: tests/UtdSV/ctu_clsp_synch_jldl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspSynchJldlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_synch_jldl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspSynchJldlVTest, ReportsUnsupportedTypespec) {
  // line 117: dffrle_ns u_start_clk_dl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrle_ns"), 117, 5), nullptr)
      << "dffrle_ns at line 117";
  // line 132: ctu_synch_cl_dl u_ctu_dram02_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 132, 5), nullptr)
      << "ctu_synch_cl_dl at line 132";
  // line 139: ctu_synch_cl_dl u_ctu_dram13_dram_cken (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_cl_dl"), 139, 5), nullptr)
      << "ctu_synch_cl_dl at line 139";
  // line 156: ctu_synch_jl_dl #(3) u_ctu_ddr0_dll_delayctr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 156, 5), nullptr)
      << "ctu_synch_jl_dl at line 156";
  // line 166: ctu_synch_jl_dl #(3) u_ctu_ddr1_dll_delayctr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctu_synch_jl_dl"), 166, 5), nullptr)
      << "ctu_synch_jl_dl at line 166";
  // Sampled: 18 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
