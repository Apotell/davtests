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
// Arguments: ctu_clsp_synch_cljl.v.hlc
// Source: tests/UtdSV/ctu_clsp_synch_cljl.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspSynchCljlVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_synch_cljl.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspSynchCljlVTest, ReportsUnsupportedTypespec) {
  // line 98: dffrl_ns u_clsp_ctrl_srarm_jl( .rst_l (start_clk_jl), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 98, 6), nullptr)
      << "dffrl_ns at line 98";
  // line 113: dffrl_ns u_ctu_dram02_cken_jl( .rst_l (start_clk_jl), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 113, 6), nullptr)
      << "dffrl_ns at line 113";
  // line 119: dffrl_ns u_ctu_dram13_cken_jl( .rst_l (start_clk_jl), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 119, 6), nullptr)
      << "dffrl_ns at line 119";
  // line 134: dffrl_ns u_ctu_iob_cken_jl( .rst_l (start_clk_jl), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 134, 6), nullptr)
      << "dffrl_ns at line 134";
  // line 148: dffrl_ns u_ctu_efc_cken_jl( .rst_l (start_clk_jl), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 148, 6), nullptr)
      << "dffrl_ns at line 148";
  // line 165: dffsl_async_ns u_ctu_jbusl_cken_jl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 165, 6), nullptr)
      << "dffsl_async_ns at line 165";
  // line 183: dffsl_async_ns u_ctu_jbusr_cken_jl(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 183, 6), nullptr)
      << "dffsl_async_ns at line 183";
  // line 200: dffrl_ns u_ctu_jbi_cken_jl( .rst_l (start_clk_jl), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_ns"), 200, 6), nullptr)
      << "dffrl_ns at line 200";
  // line 217: dffsl_async_ns u_ctu_dbg_cken_jl( .set_l (io_pwron_rst_l), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 217, 6), nullptr)
      << "dffsl_async_ns at line 217";
  // line 234: dffsl_async_ns u_ctu_misc_cken_jl( .set_l (io_pwron_rst_l), /*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 234, 6), nullptr)
      << "dffsl_async_ns at line 234";
  // line 247: dff_ns u_iob_ctu_l2_tr_jl(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 247, 6), nullptr)
      << "dff_ns at line 247";
  // line 261: dff_ns u_iob_ctu_tr_jl(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 261, 6), nullptr)
      << "dff_ns at line 261";
  // line 274: dff_ns u_jbi_ctu_tr_jl(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 274, 6), nullptr)
      << "dff_ns at line 274";
  // line 287: dff_ns u_dram02_ctu_tr_jl (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 287, 6), nullptr)
      << "dff_ns at line 287";
  // line 293: dff_ns u_dram13_ctu_tr_jl (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 293, 6), nullptr)
      << "dff_ns at line 293";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
