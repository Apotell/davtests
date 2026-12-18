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
// Arguments: t_lint_comb_bad.hlc
// Source: tests/Verilator/t_lint_comb_bad.v
//
// CompIllegalStatementInProcedure: always_comb shall not contain blocking timing or event controls
// (Sec 9.2.2.2); @(*) is one.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TLintCombBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_lint_comb_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TLintCombBadTest, ReportsCompIllegalStatementInProcedure) {
  // line 13: always_comb @(*) begin
  EXPECT_NE(findEvent(EventType::CompIllegalStatementInProcedure, std::string_view("t"), 13, 16), nullptr)
      << "t at line 13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
