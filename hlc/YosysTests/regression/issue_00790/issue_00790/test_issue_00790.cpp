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
// Arguments: issue_00790.hlc
// Source: tests/YosysTests/regression/issue_00790/top_assert.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00790Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00790.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00790Test, ReportsCompMultiplyDefinedDesignUnit) {
  // line 1: module mcve(i_clk, i_value, o_value);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("mcve"), 1, 1), nullptr)
      << "mcve at line 1";
  // line 35: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 35, 1), nullptr)
      << "top at line 35";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
