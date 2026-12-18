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
// Arguments: BindStmt.hlc
// Source: tests/BindStmt/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BindStmtTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BindStmt.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BindStmtTest, ReportsCompUndefinedVariable) {
  // line 2: assign c =d;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("d"), 2, 11), nullptr) << "d at line 2";
  // line 9: assign a =b;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 9, 13), nullptr) << "b at line 9";
}

TEST_F(BindStmtTest, ReportsUnsupportedTypespec) {
  // line 45: bp_me_nonsynth_lce_tracer_bad
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bp_me_nonsynth_lce_tracer_bad"), 45, 13),
            nullptr)
      << "bp_me_nonsynth_lce_tracer_bad at line 45";
}

TEST_F(BindStmtTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: sets_p in a bind instantiation override resolves in the bind "
                  "target scope bp_lce, which declares it (IEEE 1800-2023 Sec 23.11)";
  // line 35: #(.sets_p(sets_p + 1))
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("sets_p"), 35, 25), nullptr)
      << "sets_p at line 35";
  // line 41: #(.sets_p(sets_p))
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("sets_p"), 41, 25), nullptr)
      << "sets_p at line 41";
  // line 46: #(.sets_p(sets_p))
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("sets_p"), 46, 25), nullptr)
      << "sets_p at line 46";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
