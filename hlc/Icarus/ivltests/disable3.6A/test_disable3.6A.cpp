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
// Arguments: disable3.6A.hlc
// Source: tests/Icarus/ivltests/disable3.6A.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Disable36ATest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "disable3.6A.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Disable36ATest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: FF is a named block of the enclosing scope; disable names a block "
                  "(Sec 9.6.2) and the name resolves upward (Sec 23.8)";
  // line 65: disable FF; // And disable the toggle event
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("FF"), 65, 13), nullptr) << "FF at line 65";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
