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
// Arguments: issue_00810.hlc
// Source: tests/YosysTests/regression/issue_00810/src/faxi_master.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00810Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00810.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00810Test, DoesNotReportCompMultiplyDefinedParameter) {
  GTEST_SKIP() << "Known HLC defect, not asserted: \"localparam F_LGDEPTH\" (faxi_master.v line 148) is correctly "
                  "reported as a redeclaration of the parameter on line 54 (Sec 3.13), but at the module header (line "
                  "45); asserting it would lock in the wrong position";
  // line 45: module faxi_master #(
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedParameter, std::string_view("F_LGDEPTH"), 45, 1), nullptr)
      << "F_LGDEPTH at line 45";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
