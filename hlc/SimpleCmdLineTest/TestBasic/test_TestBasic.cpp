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

// Command-line test: source files that do not exist.
// Arguments (TestBasic.hlc): -wd ../../../tests/SimpleCmdLineTest -d ast -d db bad command
// "bad" and "command" are taken as source files and neither exists. The event is raised while the
// command line is parsed, so -nocompile is passed: only the command line is parsed.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TestBasicTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "TestBasic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TestBasicTest, ReportsCmdVerilogFileDoesNotExist) {
  EXPECT_NE(findEvent(EventType::CmdVerilogFileDoesNotExist), nullptr)
      << "CmdVerilogFileDoesNotExist expected for: the source files bad and command, which do not exist";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
