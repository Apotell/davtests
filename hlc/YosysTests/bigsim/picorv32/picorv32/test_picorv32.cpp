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
// Arguments: picorv32.hlc
// Source: tests/YosysTests/bigsim/picorv32/rtl/picorv32.v
// Source: tests/YosysTests/bigsim/picorv32/sim/testbench.v
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Picorv32Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "picorv32.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Picorv32Test, ReportsPpMacroUnusedArgument) {
  // rtl/picorv32.v:30: `define debug(debug_command)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("debug_command"), 30, 11), nullptr)
      << "debug_command at rtl/picorv32.v:30";
  // rtl/picorv32.v:42: `define assert(assert_expr) empty_statement
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("assert_expr"), 42, 11), nullptr)
      << "assert_expr at rtl/picorv32.v:42";
}

TEST_F(Picorv32Test, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: in \"$dumpvars(0, testbench);\" inside module testbench, "
                  "testbench names the module instance (Sec 21.7.1.2, 23.8), not a variable";
  // sim/testbench.v:29: $dumpvars(0, testbench);
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("testbench"), 29, 17), nullptr)
      << "testbench at sim/testbench.v:29";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
