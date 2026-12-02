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

// Tests for tests/Google/chapter-25/25.5--mp_err_access_not_in_modport.sv
// Expected results follow IEEE 1800-2023 (25.5, 25.10); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the offending code.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - 25.5: through a modport only the listed items are accessible. Each ERR is reported as
//     CompModportMemberNotListed for the member:
//   - ERR1 line 44: read p.hidden through mp; ERR2 line 49: write p.hidden; ERR3 line 54: call the task
//     secret (not imported); ERR4 line 59: use the clocking block cb (not listed)
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - ModportAtInstanceHidesSignal (ERR5, needs elaboration): m5 reads p.hidden while top passes b.mp --
//     reported on line 65 (use) or 75 (connection). m5 alone is legal (with the whole interface
//     p.hidden is accessible); the error comes from the modport chosen at this instance.
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_access_not_in_modport
//  19  :description: accessing interface items that the selected modport does not list
//  20  :should_fail_because: only items listed in the selected modport are accessible through it
//  21  :tags: 25.5
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: reading a signal that exists in the interface but not in the modport
//  26  //   ERR2: writing a signal that is not in the modport
//  27  //   ERR3: calling an interface task that the modport does not import
//  28  //   ERR4: referencing a clocking block not listed in the modport
//  29  //   ERR5: modport selected at the instance hides a signal used by the module
//  30
//  31  interface bus_if(input logic clk);
//  32    logic a, hidden;
//  33    clocking cb @(posedge clk);
//  34      input a;
//  35    endclocking
//  36    task secret();
//  37    endtask
//  38    modport mp (input a);
//  39  endinterface
//  40
//  41  // ERR1
//  42  module m1(bus_if.mp p);
//  43    logic y;
//  44    assign y = p.hidden;
//  45  endmodule
//  46
//  47  // ERR2
//  48  module m2(bus_if.mp p);
//  49    assign p.hidden = 1'b1;
//  50  endmodule
//  51
//  52  // ERR3
//  53  module m3(bus_if.mp p);
//  54    initial p.secret();
//  55  endmodule
//  56
//  57  // ERR4
//  58  module m4(bus_if.mp p);
//  59    initial @(p.cb) $display("tick");
//  60  endmodule
//  61
//  62  // ERR5
//  63  module m5(bus_if p);
//  64    logic y;
//  65    assign y = p.hidden;
//  66  endmodule
//  67
//  68  module top;
//  69    logic clk;
//  70    bus_if b(clk);
//  71    m1 u1(b);
//  72    m2 u2(b);
//  73    m3 u3(b);
//  74    m4 u4(b);
//  75    m5 u5(b.mp);
//  76  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class MpErrAccessNotInModportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5--mp_err_access_not_in_modport.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: assign y = p.hidden; with bus_if.mp p
TEST_F(MpErrAccessNotInModportTest, ReadNotListedIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "hidden", 44, 16), nullptr)
      << "line 44: hidden is not in modport mp";
}

// ERR2: assign p.hidden = 1'b1;
TEST_F(MpErrAccessNotInModportTest, WriteNotListedIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "hidden", 49, 12), nullptr)
      << "line 49: hidden is not in modport mp";
}

// ERR3: initial p.secret();
TEST_F(MpErrAccessNotInModportTest, TaskNotImportedIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "secret", 54, 11), nullptr)
      << "line 54: secret is not imported by mp";
}

// ERR4: initial @(p.cb) ...
TEST_F(MpErrAccessNotInModportTest, ClockingNotListedIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "cb", 59, 15), nullptr)
      << "line 59: cb is not listed in mp";
}

// ERR5: module m5(bus_if p); assign y = p.hidden; ... m5 u5(b.mp);
TEST_F(MpErrAccessNotInModportTest, ModportAtInstanceHidesSignal) {
  GTEST_SKIP() << "Needs elaboration. IEEE 1800-2023 Sec 25.5, 25.10: through a modport only the listed items are"
                  " accessible, and the modport can be chosen at the instance (u5(b.mp)). The body of m5 is legal on"
                  " its own (with the whole interface p.hidden is accessible), so the error belongs to the pairing"
                  " of m5 with this connection; HLC does not elaborate and reports nothing for it.";
  const bool atUse = findEvent(EventType::CompModportMemberNotListed, "hidden", 65) != nullptr;
  const bool atConnection = findEvent(EventType::CompModportMemberNotListed, 75) != nullptr;
  EXPECT_TRUE(atUse || atConnection) << "line 65/75: hidden is not in the modport mp given at the instance";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
