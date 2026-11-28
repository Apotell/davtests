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

// Tests for tests/Google/chapter-25/25.5--mp_err_duplicates.sv
// Expected results follow IEEE 1800-2023 (25.5, 25.5.4); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the second definition.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - Each duplicate is reported as CompDuplicateDeclaration for the name defined twice:
//   - ERR1 line 35: modport mp declared a second time in if_err1
//   - ERR2 line 41: 'input a, a' -- a listed twice (25.5.4: once a port identifier has been defined,
//     there shall not be another port definition with this same name)
//   - ERR3 line 47: a listed as input and as output
//   - ERR4 line 53: .P defined twice
//   - ERR5 line 60: .R(...) reuses the simple port name R
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_duplicates
//  19  :description: duplicate names inside and between modports
//  20  :should_fail_because: a modport name or modport port identifier shall not be defined twice
//  21  :tags: 25.5
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: two modports with the same name in one interface
//  26  //   ERR2: same signal listed twice in one modport
//  27  //   ERR3: same signal listed under two different directions in one modport
//  28  //   ERR4: same port expression name .P defined twice in one modport
//  29  //   ERR5: port expression name equal to a simple port name in the same modport
//  30
//  31  // ERR1
//  32  interface if_err1;
//  33    logic a, b;
//  34    modport mp (input a);
//  35    modport mp (output b);
//  36  endinterface
//  37
//  38  // ERR2
//  39  interface if_err2;
//  40    logic a;
//  41    modport mp (input a, a);
//  42  endinterface
//  43
//  44  // ERR3
//  45  interface if_err3;
//  46    logic a;
//  47    modport mp (input a, output a);
//  48  endinterface
//  49
//  50  // ERR4
//  51  interface if_err4;
//  52    logic [7:0] r;
//  53    modport mp (output .P(r[3:0]), .P(r[7:4]));
//  54  endinterface
//  55
//  56  // ERR5
//  57  interface if_err5;
//  58    logic [7:0] r;
//  59    logic R;
//  60    modport mp (input R, output .R(r[0]));
//  61  endinterface
//  62
//  63  module top;
//  64    if_err1 u1();
//  65    if_err2 u2();
//  66    if_err3 u3();
//  67    if_err4 u4();
//  68    if_err5 u5();
//  69  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class MpErrDuplicatesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5--mp_err_duplicates.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: modport mp (input a); modport mp (output b);
TEST_F(MpErrDuplicatesTest, DuplicateModportNameIsRejected) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "mp", 35, 11), nullptr)
      << "line 35: modport mp is declared twice";
}

// ERR2: modport mp (input a, a);
TEST_F(MpErrDuplicatesTest, SignalListedTwiceIsRejected) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "a", 41, 24), nullptr) << "line 41: a is listed twice";
}

// ERR3: modport mp (input a, output a);
TEST_F(MpErrDuplicatesTest, SignalWithTwoDirectionsIsRejected) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "a", 47, 31), nullptr) << "line 47: a is listed twice";
}

// ERR4: modport mp (output .P(r[3:0]), .P(r[7:4]));
TEST_F(MpErrDuplicatesTest, ExpressionNameTwiceIsRejected) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "P", 53, 35), nullptr)
      << "line 53: port name P is defined twice";
}

// ERR5: modport mp (input R, output .R(r[0]));
TEST_F(MpErrDuplicatesTest, ExpressionNameEqualsPortIsRejected) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "R", 60, 32), nullptr)
      << "line 60: port name R is defined twice";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
