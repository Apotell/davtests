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

// IEEE 1800-2023 Sec 28.16.2.2: "The third delay in a trireg net declaration shall specify the
// charge decay time. [...] The charge decay time specification in a trireg net declaration shall be
// preceded by a rise and a fall delay specification." Syntax 6-2: delay3 ::= # delay_value | # (
// mintypmax_expression [ , mintypmax_expression [ , mintypmax_expression ] ] ), so empty rise and
// fall positions before the decay time are a syntax error.
// Source: tests/Google/chapter-28/28.16.2.2--decay_without_rise_fall_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DecayWithoutRiseFallErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.16.2.2--decay_without_rise_fall_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(DecayWithoutRiseFallErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 25, 11), nullptr) << "at ','";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
