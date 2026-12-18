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
// Arguments: issue_00896.hlc
// Source: tests/YosysTests/regression/issue_00896/testbench.v
//
// PpCannotOpenIncludeFile: the file named by `include is found neither relative to the including file
// nor in the include directories given on the command line (Sec 22.4).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00896Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00896.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00896Test, ReportsPpCannotOpenIncludeFile) {
  // line 1: `include "../outreg.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("../outreg.v"), 1, 1), nullptr)
      << "../outreg.v at line 1";
}

TEST_F(Issue00896Test, ReportsUnsupportedTypespec) {
  // line 35: dut_syn dut_syn_i(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dut_syn"), 35, 2), nullptr)
      << "dut_syn at line 35";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
