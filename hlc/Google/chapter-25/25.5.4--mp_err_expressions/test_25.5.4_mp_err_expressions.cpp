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

// Tests for tests/Google/chapter-25/25.5.4--mp_err_expressions.sv
// Expected results follow IEEE 1800-2023 (25.5, 25.5.4, 23.3.3); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the offending code.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - 25.5.4: a port expression shall resolve to a legal expression for its port direction:
//   - ERR1 line 33: output .Q(2) -- a constant cannot be an output -> CompIllegalModportExpression for Q
//   - ERR2 line 39: inout .Q(x) with const x -> CompIllegalModportExpression for Q
//   - ERR3 line 45: .P(missing[3:0]) names an undeclared object -> CompModportUndefinedPort for missing
//   - ERR4 line 51: ref .C({hi, lo}) -- a concatenation is not a variable -> CompIllegalModportExpression for C
//   - ERR5 line 61: m5 writes the input port expression p.P -> CompAssignmentToInputPort for p.P
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_expressions
//  19  :description: illegal modport expressions
//  20  :should_fail_because: a modport expression must be a legal expression for its port direction
//  21  :tags: 25.5.4
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: constant literal port expression declared as output
//  26  //   ERR2: const variable port expression declared as inout
//  27  //   ERR3: port expression that references an undeclared name
//  28  //   ERR4: concatenation port expression used as ref
//  29  //   ERR5: writing to an input port expression from the module
//  30
//  31  // ERR1
//  32  interface if_err1;
//  33    modport mp (output .Q(2));
//  34  endinterface
//  35
//  36  // ERR2
//  37  interface if_err2;
//  38    const int x = 1;
//  39    modport mp (inout .Q(x));
//  40  endinterface
//  41
//  42  // ERR3
//  43  interface if_err3;
//  44    logic [7:0] r;
//  45    modport mp (input .P(missing[3:0]));
//  46  endinterface
//  47
//  48  // ERR4
//  49  interface if_err4;
//  50    logic [3:0] hi, lo;
//  51    modport mp (ref .C({hi, lo}));
//  52  endinterface
//  53
//  54  interface if_ok;
//  55    logic [7:0] r;
//  56    modport mp (input .P(r[3:0]));
//  57  endinterface
//  58
//  59  // ERR5
//  60  module m5(if_ok.mp p);
//  61    assign p.P = 4'h0;
//  62  endmodule
//  63
//  64  module top;
//  65    if_err1 u1();
//  66    if_err2 u2();
//  67    if_err3 u3();
//  68    if_err4 u4();
//  69    if_ok   uok();
//  70    m5 u5(uok);
//  71  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class MpErrExpressionsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5.4--mp_err_expressions.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: modport mp (output .Q(2));
TEST_F(MpErrExpressionsTest, ConstantAsOutputIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalModportExpression, "Q", 33, 25), nullptr)
      << "line 33: a constant cannot be an output port expression";
}

// ERR2: modport mp (inout .Q(x)); with const int x
TEST_F(MpErrExpressionsTest, ConstAsInoutIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalModportExpression, "Q", 39, 24), nullptr)
      << "line 39: a const variable cannot be an inout port expression";
}

// ERR3: modport mp (input .P(missing[3:0]));
TEST_F(MpErrExpressionsTest, UndeclaredNameIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "missing", 45, 24), nullptr)
      << "line 45: missing is not declared";
}

// ERR4: modport mp (ref .C({hi, lo}));
TEST_F(MpErrExpressionsTest, ConcatenationAsRefIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalModportExpression, "C", 51, 22), nullptr)
      << "line 51: a concatenation cannot be a ref port expression";
}

// ERR5: assign p.P = 4'h0; with input .P(r[3:0])
TEST_F(MpErrExpressionsTest, WriteToInputExpressionIsRejected) {
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, "p.P", 61, 10), nullptr)
      << "line 61: P is an input of modport mp";
}

TEST_F(MpErrExpressionsTest, UndeclaredNameInModportExpressionIsUndefined) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "missing", 45, 24), nullptr) << "Sec 25.5.4: a modport expression may only reference names declared in the interface";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
