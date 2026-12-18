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
// Arguments: issue_00329.hlc
// Source: tests/YosysTests/regression/issue_00329/top.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00329Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00329.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00329Test, ReportsCompUndefinedVariable) {
  // line 37: assign exp_tgt_rq_samp_int = {NTGT{init_exp_rq_ff}} & tgt_sel;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("init_exp_rq_ff"), 37, 36), nullptr)
      << "init_exp_rq_ff at line 37";
  // line 30: assign tgt_sel = addr_dec(init_hb_addr_ff);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("init_hb_addr_ff"), 30, 31), nullptr)
      << "init_hb_addr_ff at line 30";
  // line 33: assign tgt_sel = addr_dec_comp(init_hb_addr_ff,BASE_ADDR_VEC,ADDR_MASK_VEC);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("init_hb_addr_ff"), 33, 36), nullptr)
      << "init_hb_addr_ff at line 33";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
