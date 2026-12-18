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
// Arguments: lsu_tagdp.v.hlc
// Source: tests/UtdSV/lsu_tagdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuTagdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_tagdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuTagdpVTest, ReportsUnsupportedTypespec) {
  // line 90: mux4ds #(31) dtag_rdata_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 90, 1), nullptr)
      << "mux4ds at line 90";
  // line 102: dff_s #(31) dtag_rdata_sel_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 102, 1), nullptr)
      << "dff_s at line 102";
  // line 108: mux4ds #(64) lsu_misc_rdata_sel (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 108, 1), nullptr)
      << "mux4ds at line 108";
  // line 120: dff_s #(64) lsu_misc_rdata_w2_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 120, 1), nullptr)
      << "dff_s at line 120";
  // line 132: dff_s #(4) dtag_rdata_parity_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 132, 1), nullptr)
      << "dff_s at line 132";
  // line 169: dff_s #(4) dtag_rdata_w0_8b_parity_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 169, 1), nullptr)
      << "dff_s at line 169";
  // line 175: dff_s #(4) dtag_rdata_w1_8b_parity_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 175, 1), nullptr)
      << "dff_s at line 175";
  // line 181: dff_s #(4) dtag_rdata_w2_8b_parity_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 181, 1), nullptr)
      << "dff_s at line 181";
  // line 187: dff_s #(4) dtag_rdata_w3_8b_parity_g_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 187, 1), nullptr)
      << "dff_s at line 187";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
