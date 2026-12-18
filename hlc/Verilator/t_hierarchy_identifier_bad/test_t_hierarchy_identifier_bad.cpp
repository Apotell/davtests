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
// Arguments: t_hierarchy_identifier_bad.hlc
// Source: tests/Verilator/t_hierarchy_identifier_bad.v
//
// CompUnmatchedLabel: an end label shall be the same as the name of the block or declaration it closes
// (Sec 9.3.5, 23.2.1, 27.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class THierarchyIdentifierBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_hierarchy_identifier_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(THierarchyIdentifierBadTest, ReportsCompUnmatchedLabel) {
  // line 6: module t (/*AUTOARG*/
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("t"), 6, 1), nullptr) << "t at line 6";
  // line 30: if (cnt==SIZE) begin : if_cnt_finish
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("if_cnt_finish"), 30, 27), nullptr)
      << "if_cnt_finish at line 30";
  // line 36: for (i=0; i<SIZE; i=i+1) begin : generate_for
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("generate_for"), 36, 29), nullptr)
      << "generate_for at line 36";
  // line 43: if (SIZE>0) begin : generate_if_if
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("generate_if_if"), 43, 16), nullptr)
      << "generate_if_if at line 43";
  // line 47: else begin : generate_if_else
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("generate_if_else"), 47, 9), nullptr)
      << "generate_if_else at line 47";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
