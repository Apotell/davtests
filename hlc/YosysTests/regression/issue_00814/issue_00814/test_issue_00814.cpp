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
// Arguments: issue_00814.hlc
// Source: tests/YosysTests/regression/issue_00814/top.v
// Source: tests/YosysTests/regression/issue_00814/testbench.v
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00814Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00814.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00814Test, ReportsCompUndefinedVariable) {
  // issue_00814/top.v:10: out <= { out[UNDEFINED-1:0], in };
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("UNDEFINED"), 10, 18), nullptr)
      << "UNDEFINED at issue_00814/top.v:10";
  // issue_00814/top.v:12: out <= { 1'b0, out[UNDEFINED-1:1] };
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("UNDEFINED"), 12, 24), nullptr)
      << "UNDEFINED at issue_00814/top.v:12";
  // issue_00814/testbench.v:32: out <= { out[UNDEFINED-1:0], in };
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("UNDEFINED"), 32, 16), nullptr)
      << "UNDEFINED at issue_00814/testbench.v:32";
  // issue_00814/testbench.v:34: out <= { 1'b0, out[UNDEFINED-1:1] };
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("UNDEFINED"), 34, 22), nullptr)
      << "UNDEFINED at issue_00814/testbench.v:34";
}

TEST_F(Issue00814Test, ReportsIllegalWireLhs) {
  // issue_00814/testbench.v:29: initial out = 0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 29, 11), nullptr)
      << "out at issue_00814/testbench.v:29";
  // issue_00814/testbench.v:32: out <= { out[UNDEFINED-1:0], in };
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 32, 3), nullptr)
      << "out at issue_00814/testbench.v:32";
  // issue_00814/testbench.v:34: out <= { 1'b0, out[UNDEFINED-1:1] };
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("out"), 34, 3), nullptr)
      << "out at issue_00814/testbench.v:34";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
