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
// Arguments: spu_mast.v.hlc
// Source: tests/UtdSV/spu_mast.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SpuMastVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "spu_mast.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpuMastVTest, ReportsUnsupportedTypespec) {
  // line 93: dff_s #(1) streq_ack_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 93, 1), nullptr) << "dff_s at line 93";
  // line 108: dffre_s #(1) spu_mast_done_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 108, 1), nullptr)
      << "dffre_s at line 108";
  // line 127: dff_s #(1) spu_mast_done_wen_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 127, 1), nullptr)
      << "dff_s at line 127";
  // line 132: dffre_s #(1) spu_mast_done_stack_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 132, 1), nullptr)
      << "dffre_s at line 132";
  // line 149: dff_s #(1) idle_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 149, 1), nullptr)
      << "dff_s at line 149";
  // line 154: dffr_s #(1) rdmem_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 154, 1), nullptr)
      << "dffr_s at line 154";
  // line 159: dffr_s #(1) wait4stdrain_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 159, 1), nullptr)
      << "dffr_s at line 159";
  // line 164: dffr_s #(1) laststreq_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffr_s"), 164, 1), nullptr)
      << "dffr_s at line 164";
  // line 198: dff_s #(1) dly_tr2rdmem_frm_idle_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 198, 1), nullptr)
      << "dff_s at line 198";
  // line 235: dff_s #(1) tr2laststreq_frm_wait4stdrain_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 235, 1), nullptr)
      << "dff_s at line 235";
  // line 250: dff_s #(1) cur_rdmem_state_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 250, 1), nullptr)
      << "dff_s at line 250";
  // line 256: dff_s #(2) cur_rdmem_state_dly_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 256, 1), nullptr)
      << "dff_s at line 256";
  // line 287: dff_s #(1) tr2rdmem_frm_wait4stdrain_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 287, 1), nullptr)
      << "dff_s at line 287";
  // line 293: dff_s #(1) tr2rdmem_frm_wait4stdrain_dly_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 293, 1), nullptr)
      << "dff_s at line 293";
  // line 312: dffre_s #(2) rd_cntr_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 312, 1), nullptr)
      << "dffre_s at line 312";
  // line 319: dffre_s #(1) start_stop_ff (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffre_s"), 319, 1), nullptr)
      << "dffre_s at line 319";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
