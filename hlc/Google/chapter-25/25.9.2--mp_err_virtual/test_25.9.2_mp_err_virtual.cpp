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

// Tests for tests/Google/chapter-25/25.9.2--mp_err_virtual.sv
// Expected results follow IEEE 1800-2023 (25.5, 25.9, 25.9.2, 25.10); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the offending code.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - 25.9: a modport selected in a virtual interface declaration is part of its type:
//   - ERR1 line 54: v_tb (A_Bus.TB) = v_dut (A_Bus.DUT) -- different modports -> CompIllegalVirtualInterface
//     for v_dut
//   - ERR2 line 49: 'virtual A_Bus.NOPE' -- A_Bus has no modport NOPE -> UnsupportedTypespec for the
//     unknown type A_Bus::NOPE
//   - ERR3 line 56: v_plain (no modport) = v_tb (modport TB) -> CompIllegalVirtualInterface for v_tb (only
//     the opposite direction is allowed)
//   - ERR4 line 58: v_tb (A_Bus.TB) = b.TB (B_Bus) -> CompIllegalVirtualInterface for b.TB
//   - ERR5 line 60: v_tb.hidden -- hidden is not in modport TB -> CompModportMemberNotListed for hidden
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_virtual
//  19  :description: illegal assignments between virtual interfaces with modports
//  20  :should_fail_because: virtual interface modports are part of the type and must match on assignment and access
//  21  :tags: 25.9.2
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: virtual with modport TB assigned from a virtual with modport DUT
//  26  //   ERR2: virtual interface declared with a modport that does not exist
//  27  //   ERR3: virtual with modport assigned to a virtual without modport
//  28  //   ERR4: virtual with modport of interface A assigned a modport of interface B
//  29  //   ERR5: access through a virtual modport to a signal that the modport hides
//  30
//  31  interface A_Bus;
//  32    logic req, gnt, hidden;
//  33    modport DUT (input req, output gnt);
//  34    modport TB (output req, input gnt);
//  35  endinterface
//  36
//  37  interface B_Bus;
//  38    logic req, gnt;
//  39    modport TB (output req, input gnt);
//  40  endinterface
//  41
//  42  module top;
//  43    A_Bus a();
//  44    B_Bus b();
//  45    virtual A_Bus.TB  v_tb;
//  46    virtual A_Bus.DUT v_dut;
//  47    virtual A_Bus     v_plain;
//  48    // ERR2
//  49    virtual A_Bus.NOPE v_bad;
//  50    logic y;
//  51    initial begin
//  52      v_dut = a;
//  53      // ERR1
//  54      v_tb = v_dut;
//  55      // ERR3
//  56      v_plain = v_tb;
//  57      // ERR4
//  58      v_tb = b.TB;
//  59      // ERR5
//  60      y = v_tb.hidden;
//  61    end
//  62  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class MpErrVirtualTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9.2--mp_err_virtual.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: v_tb = v_dut;
TEST_F(MpErrVirtualTest, DifferentModportIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalVirtualInterface, "v_dut", 54, 12), nullptr)
      << "line 54: TB and DUT are different modports";
}

// ERR2: virtual A_Bus.NOPE v_bad;
TEST_F(MpErrVirtualTest, UnknownModportIsRejected) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "A_Bus::NOPE", 49, 11), nullptr)
      << "line 49: A_Bus has no modport NOPE";
}

// ERR3: v_plain = v_tb;
TEST_F(MpErrVirtualTest, ModportToPlainIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalVirtualInterface, "v_tb", 56, 15), nullptr)
      << "line 56: a virtual with a modport cannot be assigned to one without";
}

// ERR4: v_tb = b.TB;
TEST_F(MpErrVirtualTest, OtherInterfaceModportIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalVirtualInterface, "b.TB", 58, 12), nullptr)
      << "line 58: B_Bus.TB is not A_Bus.TB";
}

// ERR5: y = v_tb.hidden;
TEST_F(MpErrVirtualTest, HiddenMemberIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "hidden", 60, 14), nullptr)
      << "line 60: hidden is not in modport TB";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
