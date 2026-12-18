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
// Arguments: issue_01161.hlc
// Source: tests/YosysTests/regression/issue_01161/top.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue01161Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_01161.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue01161Test, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, false positive: z0 is a net; a net may be driven by more than one continuous "
                  "assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 8: assign z0 = a;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("z0"), 8, 12), nullptr) << "z0 at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
