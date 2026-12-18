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
// Arguments: t_lint_modport_dir_bad.hlc
// Source: tests/Verilator/t_lint_modport_dir_bad.v
//
// CompAssignmentToInputPort: a variable reached through a modport input shall not be assigned (Sec 25.5,
// 23.3.3.2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TLintModportDirBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_lint_modport_dir_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TLintModportDirBadTest, ReportsCompAssignmentToInputPort) {
  // line 25: assign dummy_in.signal = signal_i;
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, std::string_view("dummy_in.signal"), 25, 11), nullptr)
      << "dummy_in.signal at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
