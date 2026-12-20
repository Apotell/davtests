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

// IEEE 1800-2023 Sec 28.13: "The tran, tranif0, and tranif1 switches shall not affect signal
// strength across the bidirectional terminals". Sec 28.3.2: "Only the instances of the gate
// primitives shown in Table 28-2 can have the drive strength specification." Syntax 28-1:
// pass_switchtype pass_switch_instance, so the parenthesis after tran opens an unnamed instance,
// and weak0 is not a net_lvalue: a syntax error.
// Source: tests/Google/chapter-28/28.13--tran_strength_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TranStrengthErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.13--tran_strength_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(TranStrengthErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 8), nullptr) << "at 'weak0'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
