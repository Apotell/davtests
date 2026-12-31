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

// IEEE 1800-2023 Sec 11.5.1: in an indexed part-select "the width_expr shall be a positive
// constant expression". Widths of 0, -2, 4'd0 and 1'bx are illegal; a[i+:4] and a[2-:3] are legal.
// Arguments: illegal_range.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalRangeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_range.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalRangeTest, ReportsZeroWidth) {
  EXPECT_NE(findEvent(EventType::IllegalRange, "a[i+:0]", 23, 14), nullptr) << "width 0 is not positive";
}

TEST_F(IllegalRangeTest, ReportsNegativeWidth) {
  EXPECT_NE(findEvent(EventType::IllegalRange, "a[i-:-2]", 24, 14), nullptr) << "width -2 is not positive";
}

TEST_F(IllegalRangeTest, ReportsSizedZeroWidth) {
  EXPECT_NE(findEvent(EventType::IllegalRange, "a[i+:4'd0]", 25, 14), nullptr) << "width 4'd0 is not positive";
}

TEST_F(IllegalRangeTest, ReportsUnknownWidth) {
  EXPECT_NE(findEvent(EventType::IllegalRange, "a[i+:1'bx]", 26, 14), nullptr) << "width 1'bx is not a positive constant";
}

TEST_F(IllegalRangeTest, ReportsWidthThatEvaluatesToZeroOrLess) {
  GTEST_SKIP() << "HLC checks only a literal width, e.g. 'localparam ZERO = 0; ... a[n+:ZERO]' is accepted; it should "
                  "report the width per IEEE 1800-2023 Sec 11.5.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalRange, 43), nullptr) << "ZERO is 0";
  EXPECT_NE(findEvent(EventType::IllegalRange, 44), nullptr) << "MINUS_ONE is -1";
  EXPECT_NE(findEvent(EventType::IllegalRange, 45), nullptr) << "(1-1) is 0";
}

TEST_F(IllegalRangeTest, ReportsWidthThatIsNotAConstantInteger) {
  GTEST_SKIP() << "HLC accepts a variable or real width, e.g. 'int n; ... a[n+:n]'; it should be an error per IEEE "
                  "1800-2023 Sec 11.5.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 46), nullptr) << "n is a variable";
  EXPECT_NE(findEvent(EventType::IllegalRange, 47), nullptr) << "1.5 is not an integer";
}

// IEEE 1800-2023 Sec 11.5.1: "Both msb_expr and lsb_expr shall be constant integer expressions."
TEST_F(IllegalRangeTest, ReportsNonConstantBound) {
  GTEST_SKIP()
      << "HLC accepts a variable bound, e.g. 'int n; ... a[n:0]'; it should be an error per IEEE 1800-2023 Sec "
         "11.5.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 48), nullptr) << "a[n:0]";
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 49), nullptr) << "a[3:n]";
}

// IEEE 1800-2023 Sec 11.5.1: "The first expression shall address a more significant bit than the
// second expression."
TEST_F(IllegalRangeTest, ReportsReversedBounds) {
  GTEST_SKIP() << "HLC accepts bounds in the wrong order, e.g. 'logic [7:0] a; ... a[0:3]'; it should be an error per "
                  "IEEE 1800-2023 Sec 11.5.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalRange, 50), nullptr) << "a is [7:0], so a[0:3] is reversed";
  EXPECT_NE(findEvent(EventType::IllegalRange, 51), nullptr) << "up is [0:7], so up[3:0] is reversed";
}

// IEEE 1800-2023 Sec 11.5.1: "A bit-select or part-select of a scalar, or of a real variable or real
// parameter, shall be illegal."
TEST_F(IllegalRangeTest, ReportsSelectOfScalarOrReal) {
  GTEST_SKIP() << "HLC accepts a select of something without bits, e.g. 'logic s; ... s[0]' or 'real r; ... r[0]'; it "
                  "should be an error per IEEE 1800-2023 Sec 11.5.1. Fix pending.";
  for (uint32_t line = 52; line <= 55; ++line) {
    EXPECT_NE(findEvent(EventType::IllegalOperandType, line), nullptr) << "line " << line;
  }
}

// IEEE 1800-2023 Sec 11.2.1: the operands of a constant expression are constants, parameters and calls
// of constant functions, so a variable is not one, nor is a method called on a variable.
TEST_F(IllegalRangeTest, ReportsVariableInConstantExpression) {
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "v", 68, 19), nullptr) << "v + 1";
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "v", 69, 26), nullptr) << "$clog2(v)";
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "s", 70, 19), nullptr) << "s.len()";
}

TEST_F(IllegalRangeTest, ReportsEveryNonConstantOperand) {
  GTEST_SKIP() << "HLC does not report a lone variable ('localparam P = v;'), a system function that is not constant "
                  "('localparam P = $random;'), a void function, or a variable in a packed range ('logic [v:0] x;'); "
                  "each should be an error per IEEE 1800-2023 Sec 11.2.1. Fix pending.";
  for (uint32_t line = 71; line <= 74; ++line) {
    EXPECT_NE(findEvent(EventType::NotAConstantExpression, line), nullptr) << "line " << line;
  }
}

// IEEE 1800-2023 Sec 11.2.1: "Constant built-in method calls shall have no side effects."
TEST_F(IllegalRangeTest, ReportsMethodWithSideEffectInConstantExpression) {
  GTEST_SKIP() << "HLC accepts 'localparam int Q[$] = '{1, 2}; localparam P = Q.pop_front();'; pop_front() changes the "
                  "queue, so it should be an error per IEEE 1800-2023 Sec 11.2.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalSideEffect, 75), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
