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

// IEEE 1800-2023 Sec 28.4: "The first terminal in the terminal list shall connect to the output of
//   the
// gate". Syntax 28-1: output_terminal ::= net_lvalue. The operation a & b and the constant 1'b0 are
//   not
// net lvalues, so both declarations are syntax errors (Annex A). Checked: the syntax error on each
//   line.
// Source: tests/Google/chapter-28/28.4--n_input_output_not_lvalue_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class NInputOutputNotLvalueErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.4--n_input_output_not_lvalue_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(NInputOutputNotLvalueErrTest, SyntaxErrorOnErrLine1) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 11), nullptr) << "at '&'";
}

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(NInputOutputNotLvalueErrTest, SyntaxErrorOnErrLine2) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 27, 9), nullptr) << "at '1'b0'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
