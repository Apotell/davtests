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
// Arguments: BlackParrotMuteErrors.hlc
// Source: tests/BlackParrotMuteErrors/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BlackParrotMuteErrorsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BlackParrotMuteErrors.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BlackParrotMuteErrorsTest, ReportsUnsupportedTypespec) {
  // line 575: lc_ctrl_pkg::lc_state_e state;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_state_e"), 575, 5), nullptr)
      << "lc_ctrl_pkg::lc_state_e at line 575";
  // line 576: lc_ctrl_pkg::lc_cnt_e count;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_cnt_e"), 576, 5), nullptr)
      << "lc_ctrl_pkg::lc_cnt_e at line 576";
  // line 578: lc_ctrl_pkg::lc_token_t all_zero_token;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 578, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 578";
  // line 579: lc_ctrl_pkg::lc_token_t raw_unlock_token;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 579, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 579";
  // line 580: lc_ctrl_pkg::lc_token_t test_unlock_token;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 580, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 580";
  // line 581: lc_ctrl_pkg::lc_token_t test_exit_token;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 581, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 581";
  // line 582: lc_ctrl_pkg::lc_token_t rma_token;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 582, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 582";
  // line 583: lc_ctrl_pkg::lc_id_state_e id_state;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_id_state_e"), 583, 5), nullptr)
      << "lc_ctrl_pkg::lc_id_state_e at line 583";
  // line 601: lc_ctrl_pkg::lc_state_e state;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_state_e"), 601, 5), nullptr)
      << "lc_ctrl_pkg::lc_state_e at line 601";
  // line 602: lc_ctrl_pkg::lc_cnt_e count;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_cnt_e"), 602, 5), nullptr)
      << "lc_ctrl_pkg::lc_cnt_e at line 602";
  // line 613: lc_ctrl_pkg::lc_token_t token_input;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 613, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 613";
  // line 618: lc_ctrl_pkg::lc_token_t hashed_token;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 618, 5), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 618";
  // line 763: parameter lc_ctrl_pkg::lc_token_t RndCnstRawUnlockTokenDefault =
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("lc_ctrl_pkg::lc_token_t"), 763, 13), nullptr)
      << "lc_ctrl_pkg::lc_token_t at line 763";
}

TEST_F(BlackParrotMuteErrorsTest, ReportsCompUndefinedVariable) {
  // line 887: .DataDefault(PartInvDefault[PartInfo[k].offset*8 +: PartInfo[k].size*8])
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PartInvDefault"), 887, 22), nullptr)
      << "PartInvDefault at line 887";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
