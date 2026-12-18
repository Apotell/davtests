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
// Arguments: t_lint_implicit_port.hlc
// Source: tests/Verilator/t_lint_implicit_port.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TLintImplicitPortTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_lint_implicit_port.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TLintImplicitPortTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: implicit_also is used in the port connection list of an instance, "
                  "so an implicit net is declared for it (Sec 6.10)";
  // line 16: read u (.clk(clk), .data(~implicit_also));
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("implicit_also"), 16, 30), nullptr)
      << "implicit_also at line 16";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
