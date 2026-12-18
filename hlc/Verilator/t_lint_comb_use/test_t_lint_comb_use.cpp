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
// Arguments: t_lint_comb_use.hlc
// Source: tests/Verilator/t_lint_comb_use.v
//
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TLintCombUseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_lint_comb_use.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TLintCombUseTest, ReportsCompUndefinedSystemFunction) {
  // line 25: $ignore ("ERROR : %s [%m]", $sformatf ("Illegal sel = %x", sel));
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("ignore"), 25, 5), nullptr)
      << "ignore at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
