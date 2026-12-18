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
// Arguments: t_case_write1.hlc
// Source: tests/Verilator/t_case_write1.v
//
// PpCannotOpenIncludeFile: the file named by `include is found neither relative to the including file
// nor in the include directories given on the command line (Sec 22.4).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TCaseWrite1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_case_write1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TCaseWrite1Test, ReportsPpCannotOpenIncludeFile) {
  // line 6: `include "verilated.v"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("verilated.v"), 6, 1), nullptr)
      << "verilated.v at line 6";
}

TEST_F(TCaseWrite1Test, ReportsUnsupportedTypespec) {
  // line 21: t_case_write1_tasks tasks ();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_write1_tasks"), 21, 4), nullptr)
      << "t_case_write1_tasks at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
