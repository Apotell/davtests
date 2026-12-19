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

// IEEE 1800-2023 Sec 28.14: "The rnmos, rpmos, rcmos, rtran, rtranif1, and rtranif0 devices shall
// reduce the strength of signals that pass through them according to Table 28-8." Sec 28.3.2: "Only
// the instances of the gate primitives shown in Table 28-2 can have the drive strength
// specification." Syntax 28-1: pass_en_switchtype [ delay2 ] pass_enable_switch_instance, so the
// parenthesis after rtranif0 opens an unnamed instance, and pull0 is not a net_lvalue: a syntax
// error.
// Source: tests/Google/chapter-28/28.14--rtranif0_strength_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Rtranif0StrengthErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.14--rtranif0_strength_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(Rtranif0StrengthErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 12), nullptr) << "at 'pull0'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
