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

// Tests for tests/Google/chapter-25/25.5--mp_err_undeclared_names.sv
// Expected results follow IEEE 1800-2023 (25.5, 25.5.5, 25.7); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of each undeclared name.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - 25.5: all names used in a modport shall be declared by the same interface as the modport:
//   - ERR1 line 34: ghost -> CompModportUndefinedPort
//   - ERR2 line 42: x and y belong to the enclosing if_err2, not to illegal_i -> CompModportUndefinedPort
//     naming x and naming y
//   - ERR3 lines 48-49: if_err3 declares no signals at all -> CompModportUndefinedPort for each of a, b, c, d
//     in both modports
//   - ERR4 line 55: clocking no_cb is undeclared -> CompUndefinedClockingBlock
//   - ERR5 line 61: import no_task is undeclared -> CompModportUndefinedSubroutine
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_undeclared_names
//  19  :description: modports that list names not declared by the same interface
//  20  :should_fail_because: all names used in a modport shall be declared by the same interface as the modport
//  21  :tags: 25.5
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: modport lists a signal that does not exist
//  26  //   ERR2: nested interface modport lists signals of the enclosing interface (LRM illegal_i)
//  27  //   ERR3: interface with modports but no signals at all (LRM illegal_i)
//  28  //   ERR4: modport refers to a clocking block that is not declared
//  29  //   ERR5: modport imports a task that is not declared
//  30
//  31  // ERR1
//  32  interface if_err1;
//  33    logic a;
//  34    modport mp (input a, ghost);
//  35  endinterface
//  36
//  37  // ERR2
//  38  interface if_err2;
//  39    wire x, y;
//  40    interface illegal_i;
//  41      wire a, b, c, d;
//  42      modport initiator (input a, b, x, output c, d, y);
//  43    endinterface : illegal_i
//  44  endinterface : if_err2
//  45
//  46  // ERR3
//  47  interface if_err3;
//  48    modport initiator (input a, b, output c, d);
//  49    modport target (output a, b, input c, d);
//  50  endinterface
//  51
//  52  // ERR4
//  53  interface if_err4(input logic clk);
//  54    logic a;
//  55    modport mp (clocking no_cb);
//  56  endinterface
//  57
//  58  // ERR5
//  59  interface if_err5;
//  60    logic a;
//  61    modport mp (input a, import no_task);
//  62  endinterface
//  63
//  64  module top;
//  65    logic clk;
//  66    if_err1 u1();
//  67    if_err2 u2();
//  68    if_err3 u3();
//  69    if_err4 u4(clk);
//  70    if_err5 u5();
//  71  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <cstdint>
#include <string_view>
#include <tuple>

namespace hlc {

class MpErrUndeclaredNamesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5--mp_err_undeclared_names.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: modport mp (input a, ghost);
TEST_F(MpErrUndeclaredNamesTest, UndeclaredSignalIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "ghost", 34, 24), nullptr)
      << "line 34: ghost is not declared";
}

// ERR2: modport initiator (input a, b, x, output c, d, y); inside illegal_i
TEST_F(MpErrUndeclaredNamesTest, EnclosingInterfaceSignalsAreRejected) {
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "x", 42, 36), nullptr) << "x is declared by if_err2";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "y", 42, 52), nullptr) << "y is declared by if_err2";
}

// ERR3: modports of if_err3 name a, b, c, d
TEST_F(MpErrUndeclaredNamesTest, InterfaceWithoutSignalsIsRejected) {
  const std::tuple<std::string_view, uint32_t, uint16_t> names[] = {
      {"a", 48, 28}, {"b", 48, 31}, {"c", 48, 41}, {"d", 48, 44},
      {"a", 49, 26}, {"b", 49, 29}, {"c", 49, 38}, {"d", 49, 41}};
  for (const std::tuple<std::string_view, uint32_t, uint16_t> &name : names) {
    EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, std::get<0>(name), std::get<1>(name), std::get<2>(name)),
              nullptr)
        << "line " << std::get<1>(name) << ": if_err3 declares no " << std::get<0>(name);
  }
}

// ERR4: modport mp (clocking no_cb);
TEST_F(MpErrUndeclaredNamesTest, UndeclaredClockingBlockIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUndefinedClockingBlock, "no_cb", 55, 24), nullptr)
      << "line 55: no_cb is not declared";
}

// ERR5: modport mp (input a, import no_task);
TEST_F(MpErrUndeclaredNamesTest, UndeclaredImportIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportUndefinedSubroutine, "no_task", 61, 31), nullptr)
      << "line 61: no_task is not declared";
}

TEST_F(MpErrUndeclaredNamesTest, UndeclaredModportNamesAreReportedAsUndefined) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "ghost", 34, 24), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "a", 48, 28), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "b", 48, 31), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "c", 48, 41), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "d", 48, 44), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "a", 49, 26), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "b", 49, 29), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "c", 49, 38), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "d", 49, 41), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "a", 48, 28), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "b", 48, 31), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "c", 48, 41), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "d", 48, 44), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "a", 49, 26), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "b", 49, 29), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "c", 49, 38), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "d", 49, 41), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "no_cb", 55, 24), nullptr) << "Sec 25.5: every name in a modport shall be declared by the same interface";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
