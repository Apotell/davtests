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

// IEEE 1800-2023 Sec 28.16.1: "The syntax for delays on gate primitives (including UDPs; see Clause
// 29), nets, and continuous assignments shall allow three values each for the rising, falling, and
// turn-off delays. The minimum, typical, and maximum values for each delay shall be specified as
// expressions separated by colons." Syntax 28-1: delay2 ::= # delay_value | # (
// mintypmax_expression [ , mintypmax_expression ] ); a delay_value is a single number, identifier
// or time literal, so #1:2:3 without parentheses is a syntax error.
// Source: tests/Google/chapter-28/28.16.1--mintypmax_no_parens_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class MintypmaxNoParensErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.16.1--mintypmax_no_parens_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(MintypmaxNoParensErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 8), nullptr) << "at ':'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
