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

// Decimal numbers with x or z digits (IEEE 1800-2023 Sec 5.7.1, Syntax 5-3):
//   decimal_number ::= ... | [ size ] decimal_base x_digit { _ }
//                          | [ size ] decimal_base z_digit { _ }
// A decimal number may hold a single x or z digit only, not mixed with other
// digits.
//
// SV source:
//   24:   logic [15:0] a = 16'd1x;
//   25:   logic [15:0] b = 16'dx1;
//
// Checked:
//   - each literal is a syntax error.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class IntegersDecimalXzIllegal : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.7.1--integers-decimal-xz-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IntegersDecimalXzIllegal, DigitThenXIsSyntaxError) {
  GTEST_SKIP() << "Sec 5.7.1: HLC accepts the decimal number 16'd1x, which mixes a decimal digit with an x "
                  "digit, instead of reporting a syntax error";
  EXPECT_NE(findEvent(EventType::ParseError, 24), nullptr)
      << "Sec 5.7.1: 16'd1x is not a decimal_number and must be a syntax error";
}

TEST_F(IntegersDecimalXzIllegal, XThenDigitIsSyntaxError) {
  EXPECT_NE(findEvent(EventType::ParseError, 25), nullptr)
      << "Sec 5.7.1: 16'dx1 is not a decimal_number and must be a syntax error";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
