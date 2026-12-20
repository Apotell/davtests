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

// IEEE 1800-2023 Sec 10.3.3: "If the left-hand references a scalar net, then the delay shall be
// treated in the same way as for gate delays; that is, different delays can be given for the output
// rising, falling, and changing to high impedance (see 28.16)." Sec 28.16: "Up to three values per
// output representing rise, fall, and turn-off delays can be specified". Syntax 10-1:
// continuous_assign ::= assign [ drive_strength ] [ delay3 ] list_of_net_assignments ;, and delay3
// takes at most three mintypmax expressions, so a fourth value is a syntax error.
// Source: tests/Google/chapter-28/28.16--assign_four_delays_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AssignFourDelaysErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.16--assign_four_delays_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(AssignFourDelaysErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 18), nullptr) << "at ','";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
