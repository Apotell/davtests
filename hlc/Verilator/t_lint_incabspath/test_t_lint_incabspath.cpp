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
// Arguments: t_lint_incabspath.hlc
// Source: tests/Verilator/t_lint_incabspath.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TLintIncabspathTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_lint_incabspath.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TLintIncabspathTest, ReportsPpCannotOpenIncludeFilePending) {
  GTEST_SKIP()
      << "whether the absolute path /dev/null can be opened depends on the host system, not on the source (Sec 22.4)";
  // line 6: `include "/dev/null"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("/dev/null"), 6, 1), nullptr)
      << "/dev/null at line 6";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
