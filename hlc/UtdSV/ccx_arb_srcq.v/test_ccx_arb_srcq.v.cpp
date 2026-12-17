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
// Arguments: ccx_arb_srcq.v.hlc
// Source: tests/UtdSV/ccx_arb_srcq.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CcxArbSrcqVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ccx_arb_srcq.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CcxArbSrcqVTest, ReportsUnsupportedTypespec) {
  // line 82: dff_s #(1) dff_ccx_com_atom(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 82, 4), nullptr) << "dff_s at line 82";
  // line 91: dff_s #(1) dff_ccx_com_req(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 91, 4), nullptr) << "dff_s at line 91";
  // line 100: dff_s #(1) dff_ccx_com_qf(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 100, 4), nullptr)
      << "dff_s at line 100";
  // line 110: dff_s #(1) dff_ccx_com_atomq(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 110, 4), nullptr)
      << "dff_s at line 110";
  // line 129: dff_s #(1) dff_ccx_com_shift_hi(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 129, 4), nullptr)
      << "dff_s at line 129";
  // Sampled: 7 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
