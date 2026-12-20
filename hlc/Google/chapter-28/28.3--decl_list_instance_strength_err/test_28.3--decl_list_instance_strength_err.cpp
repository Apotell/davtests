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

// IEEE 1800-2023 Sec 28.3: "All such instances shall have the same drive strength and delay
// specification." Syntax 28-1 allows the drive strength only once, after the gate type keyword;
// enable_gate_instance has no strength, so "(weak0, weak1)" after the comma is a syntax error.
// Source: tests/Google/chapter-28/28.3--decl_list_instance_strength_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DeclListInstanceStrengthErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3--decl_list_instance_strength_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(DeclListInstanceStrengthErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 25), nullptr) << "at 'weak0'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
