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

// IEEE 1800-2023 Sec 28.5: "The last terminal in the terminal list shall connect to the input of
//   the
// logic gate, and the other terminals shall connect to the outputs of the logic gate." Syntax 28-1:
// n_output_gate_instance ::= [ name_of_instance ] ( output_terminal { , output_terminal } ,
// input_terminal ), output_terminal ::= net_lvalue. In buf g(o1, ~o2, in) the second terminal ~o2
//   is an
// output but not a net lvalue, so the declaration is a syntax error (Annex A). Checked: the
// syntax error.
// Source: tests/Google/chapter-28/28.5--buf_output_not_lvalue_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BufOutputNotLvalueErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.5--buf_output_not_lvalue_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(BufOutputNotLvalueErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 15), nullptr) << "at ','";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
