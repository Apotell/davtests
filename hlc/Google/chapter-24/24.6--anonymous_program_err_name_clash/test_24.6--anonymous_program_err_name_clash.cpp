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
// Arguments: 24.6--anonymous_program_err_name_clash.hlc
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_name_clash.sv
//
// CompMultiplyDefinedTaskFunc: items of an anonymous program share the name space of the enclosing
// package (Sec 24.6), so a second function of the same name is a redeclaration (Sec 3.13).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AnonymousProgramErrNameClashTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_name_clash.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AnonymousProgramErrNameClashTest, ReportsCompMultiplyDefinedTaskFunc) {
  // line 30: function int value(); // ERR: value is already declared in the package name space
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTaskFunc, std::string_view("value"), 30, 3), nullptr)
      << "value at line 30";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
