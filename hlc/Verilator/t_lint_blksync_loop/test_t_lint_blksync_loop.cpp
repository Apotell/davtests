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
// Arguments: t_lint_blksync_loop.hlc
// Source: tests/Verilator/t_lint_blksync_loop.v
//
// CompMissingLifetimeKeyword: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword (Sec 6.21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TLintBlksyncLoopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_lint_blksync_loop.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TLintBlksyncLoopTest, ReportsCompMissingLifetimeKeyword) {
  // line 78: int tmp = x + 1;
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("tmp"), 78, 12), nullptr)
      << "tmp at line 78";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
