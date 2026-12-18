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
// Arguments: ctu_clsp_jbusgif.v.hlc
// Source: tests/UtdSV/ctu_clsp_jbusgif.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CtuClspJbusgifVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ctu_clsp_jbusgif.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CtuClspJbusgifVTest, ReportsUnsupportedTypespec) {
  // line 102: dffrl_async_ns u_dram_dbginit_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 102, 4), nullptr)
      << "dffrl_async_ns at line 102";
  // line 109: dffrl_async_ns u_jbus_grst_l(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 109, 4), nullptr)
      << "dffrl_async_ns at line 109";
  // line 134: dffrl_async_ns u_ctu_dram02_jbus_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 134, 4), nullptr)
      << "dffrl_async_ns at line 134";
  // line 140: dffrl_async_ns u_ctu_dram13_jbus_cken_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 140, 4), nullptr)
      << "dffrl_async_ns at line 140";
  // line 146: dffrl_async_ns u_ctu_iob_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 146, 4), nullptr)
      << "dffrl_async_ns at line 146";
  // line 152: dffrl_async_ns u_ctu_jbi_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 152, 4), nullptr)
      << "dffrl_async_ns at line 152";
  // line 158: dffsl_async_ns u_ctu_jbusr_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 158, 4), nullptr)
      << "dffsl_async_ns at line 158";
  // line 164: dffsl_async_ns u_ctu_jbusl_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 164, 4), nullptr)
      << "dffsl_async_ns at line 164";
  // line 170: dffrl_async_ns u_ctu_efc_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffrl_async_ns"), 170, 4), nullptr)
      << "dffrl_async_ns at line 170";
  // line 176: dffsl_async_ns u_ctu_dbg_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 176, 4), nullptr)
      << "dffsl_async_ns at line 176";
  // line 182: dffsl_async_ns u_ctu_misc_cken_muxed_nsr(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffsl_async_ns"), 182, 4), nullptr)
      << "dffsl_async_ns at line 182";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
