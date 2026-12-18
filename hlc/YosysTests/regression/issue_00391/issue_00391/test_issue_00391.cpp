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
// Arguments: issue_00391.hlc
// Source: tests/YosysTests/regression/issue_00391/top_clean.v
// Source: tests/YosysTests/regression/issue_00391/top.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00391Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00391.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00391Test, ReportsCompMultiplyDefinedDesignUnit) {
  // issue_00391/top_clean.v:1: module decode1_1(input clk,
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("decode1_1"), 1, 1), nullptr)
      << "decode1_1 at issue_00391/top_clean.v:1";
  // issue_00391/top_clean.v:45: module top(input clk);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 45, 1), nullptr)
      << "top at issue_00391/top_clean.v:45";
}

TEST_F(Issue00391Test, ReportsCompUndefinedSystemFunction) {
  // issue_00391/top.v:69: test_counts[cycles] <= $anyseq;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("anyseq"), 69, 28), nullptr)
      << "anyseq at issue_00391/top.v:69";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
