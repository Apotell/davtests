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

// Tests for 5--lexical-rules-illegal.sv: forms that break a "shall not" or "illegal" rule of
// Clause 5. Every rule here is lexical and decided by the source text alone.
//
// Checked: an error is reported at the offending token of each line (line:column in the fixture).
//
// The cases HLC does not report yet are skipped with the reason; they assert the error the
// standard requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class LexicalRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5--lexical-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LexicalRulesIllegalTest, XDigitInADecimalLiteralWithTwoDigits) {
  GTEST_SKIP() << "HLC accepts an x digit in a decimal literal with more than one digit (IEEE 1800-2023 5.7.1)";
  // 5.7.1: "In a decimal literal constant, the unsigned number token shall not contain any x, z, or
  // ? digits, unless there is exactly one digit in the token" -- 8'd1x
  EXPECT_NE(findEvent(EventType::ParseError, 24, 23), nullptr);
}

TEST_F(LexicalRulesIllegalTest, QuestionMarkDigitInADecimalLiteralWithTwoDigits) {
  // 5.7.1, as above -- 8'd?1
  EXPECT_NE(findEvent(EventType::ParseError, 25, 23), nullptr);
}

TEST_F(LexicalRulesIllegalTest, SpaceBeforeTheUnitOfAnIntegerTimeLiteral) {
  // 5.8: "Time is written in integer or fixed-point format, followed without a space by a time
  // unit"; Syntax 5-2 footnote 49 -- 1 ns
  EXPECT_NE(findEvent(EventType::ParseError, 26, 18), nullptr);
}

TEST_F(LexicalRulesIllegalTest, SpaceBeforeTheUnitOfAFixedPointTimeLiteral) {
  // 5.8, as above -- 2.5 ps
  EXPECT_NE(findEvent(EventType::ParseError, 27, 20), nullptr);
}

TEST_F(LexicalRulesIllegalTest, XDigitInAnOctalEscape) {
  GTEST_SKIP() << "HLC accepts an x digit in an octal escape sequence (IEEE 1800-2023 5.9.1)";
  // 5.9.1 Table 5-1, \ddd: "It shall be illegal for an octal_digit in an escape sequence to be an
  // x_digit or a z_digit." -- "\1x2"
  EXPECT_NE(findEvent(EventType::SyntaxError, 28, 16), nullptr);
}

TEST_F(LexicalRulesIllegalTest, ZDigitInAHexadecimalEscape) {
  GTEST_SKIP() << "HLC accepts a z digit in a hexadecimal escape sequence (IEEE 1800-2023 5.9.1)";
  // 5.9.1 Table 5-1, \xdd: "It shall be illegal for a hex_digit in an escape sequence to be an
  // x_digit or a z_digit." -- "\xz1"
  EXPECT_NE(findEvent(EventType::SyntaxError, 29, 16), nullptr);
}

TEST_F(LexicalRulesIllegalTest, AttributeInstanceInsideAnAttributeValue) {
  GTEST_SKIP() << "HLC accepts an attribute instance inside the value of an attribute (IEEE 1800-2023 5.12)";
  // 5.12: "Nesting of attribute instances is disallowed. It shall be illegal to specify the value of
  // an attribute with a constant expression that contains an attribute instance." --
  // (* foo = 1 + (* bar *) 2 *)
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 30, 16), nullptr);
}

TEST_F(LexicalRulesIllegalTest, WhiteSpaceAfterTheDollarOfASystemTaskName) {
  GTEST_SKIP() << "HLC accepts white space between $ and the name of a system task (IEEE 1800-2023 5.6.3)";
  // Syntax 5-1 footnote 55: "The $ character in a system_tf_identifier shall not be followed by
  // white_space." -- $ display("x");
  EXPECT_NE(findEvent(EventType::ParseError, 31, 11), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
