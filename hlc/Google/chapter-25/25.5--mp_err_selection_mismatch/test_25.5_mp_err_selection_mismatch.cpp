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

// Tests for tests/Google/chapter-25/25.5--mp_err_selection_mismatch.sv
// Expected results follow IEEE 1800-2023 (25.5, 23.3.3); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the offending code.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - ERR1 line 43: 'if_a.nomp' in a module header -> CompUndefinedModport for nomp
//   - ERR2 line 64: 'ia.nomp' at an instance -> CompUndefinedModport for nomp
//   - ERR3 line 66: header selects mp, instance gives other -> CompIllegalInterfacePortConnection for ia.other
//     (25.5: if both select a modport, the two shall be identical)
//   - ERR4 line 68: an if_b modport on an if_a.mp port -> CompIllegalInterfacePortConnection for ib.mp
//   - ERR5 line 70: 'sig.mp' on a plain signal -> CompIllegalInterfacePortConnection for sig.mp
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_selection_mismatch
//  19  :description: wrong or inconsistent modport selection
//  20  :should_fail_because: the selected modport must exist and be identical in header and instance for the same interface type
//  21  :tags: 25.5
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: module header selects a modport that the interface does not have
//  26  //   ERR2: instance connection selects a modport that the interface does not have
//  27  //   ERR3: header and instance select two different modports
//  28  //   ERR4: header modport of interface if_a connected to a modport of interface if_b
//  29  //   ERR5: modport selected on a plain signal instead of an interface
//  30
//  31  interface if_a;
//  32    logic x;
//  33    modport mp (input x);
//  34    modport other (output x);
//  35  endinterface
//  36
//  37  interface if_b;
//  38    logic x;
//  39    modport mp (input x);
//  40  endinterface
//  41
//  42  // ERR1
//  43  module m1(if_a.nomp p);
//  44  endmodule
//  45
//  46  module m2(if_a p);
//  47  endmodule
//  48
//  49  module m3(if_a.mp p);
//  50  endmodule
//  51
//  52  module m4(if_a.mp p);
//  53  endmodule
//  54
//  55  module m5(if_a p);
//  56  endmodule
//  57
//  58  module top;
//  59    if_a ia();
//  60    if_b ib();
//  61    logic sig;
//  62    m1 u1(ia);
//  63    // ERR2
//  64    m2 u2(ia.nomp);
//  65    // ERR3
//  66    m3 u3(ia.other);
//  67    // ERR4
//  68    m4 u4(ib.mp);
//  69    // ERR5
//  70    m5 u5(sig.mp);
//  71  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class MpErrSelectionMismatchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.5--mp_err_selection_mismatch.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: module m1(if_a.nomp p);
TEST_F(MpErrSelectionMismatchTest, UnknownModportInHeaderIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUndefinedModport, "nomp", 43, 16), nullptr) << "line 43: if_a has no modport nomp";
}

// ERR2: m2 u2(ia.nomp);
TEST_F(MpErrSelectionMismatchTest, UnknownModportAtInstanceIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUndefinedModport, "nomp", 64, 12), nullptr) << "line 64: if_a has no modport nomp";
}

// ERR3: m3 u3(ia.other); with module m3(if_a.mp p)
TEST_F(MpErrSelectionMismatchTest, DifferentModportsAreRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalInterfacePortConnection, "ia.other", 66, 9), nullptr)
      << "line 66: header mp and instance other differ";
}

// ERR4: m4 u4(ib.mp); with module m4(if_a.mp p)
TEST_F(MpErrSelectionMismatchTest, ModportOfOtherInterfaceIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalInterfacePortConnection, "ib.mp", 68, 9), nullptr)
      << "line 68: an if_b modport on an if_a port";
}

// ERR5: m5 u5(sig.mp);
TEST_F(MpErrSelectionMismatchTest, ModportOnSignalIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalInterfacePortConnection, "sig.mp", 70, 9), nullptr)
      << "line 70: sig is not an interface";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
