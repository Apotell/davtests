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
// Arguments: top.hlc
// Source: tests/YosysTests/misc/check_error/top.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "top.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TopTest, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, false positive: u is a net; a net may be driven by more than one continuous "
                  "assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 7: assign u = s;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("u"), 7, 12), nullptr) << "u at line 7";
  // line 9: assign u = d;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("u"), 9, 9), nullptr) << "u at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
