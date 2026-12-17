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
// Arguments: CheckerInst.hlc
// Source: tests/CheckerInst/dut.sv
//
// CompUsedBeforeDeclared: a checker declared in the compilation-unit scope is a compilation-unit item,
// not one of the definitions visible everywhere, so it can only be referenced after its declaration
// (Sec 3.12.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CheckerInstTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CheckerInst.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CheckerInstTest, ReportsCompUsedBeforeDeclared) {
  // line 13: my_checker check(
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, std::string_view("my_checker"), 13, 3), nullptr)
      << "my_checker at line 13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
