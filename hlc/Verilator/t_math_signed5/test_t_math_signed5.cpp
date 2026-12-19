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
// Arguments: t_math_signed5.hlc
// Source: tests/Verilator/t_math_signed5.v
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMathSigned5Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_signed5.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMathSigned5Test, ReportsPpMacroUnusedArgument) {
  // line 11: `define c(v,vs) (v)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("vs"), 11, 10), nullptr) << "vs at line 11";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
