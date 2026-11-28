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

// Tests for tests/Google/chapter-25/25.10--if_err_instance_use.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.10, 6.5, 7.4); they are not taken from any HLC log.
// Each error is checked with the event HLC defines for the rule, at the position of the offending code.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - ERR1 line 37: 'bus_if u;' without parentheses -> CompInterfaceInstanceWithoutParentheses for u
//     (25.3: interfaces are never implicitly instantiated; the instance needs '()')
//   - ERR2 line 43: arr[4] on 'bus_if arr[4]()' (indices 0..3) -> CompIndexOutOfRange for arr[4]
//   - ERR3 line 50: u.b -- bus_if declares no b -> CompUnknownInterfaceMember for b
//   - ERR4 line 57: the instance u used as a value -> CompIllegalExpressionContext for u
//   - ERR5 lines 63-64: two continuous assignments to the variable u.a -> MultipleContAssign for u.a
//     (6.5: a variable shall not have more than one continuous driver)
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: if_err_instance_use
//  19  :description: illegal uses of interface instances and their members
//  20  :should_fail_because: interface instances need parentheses, valid indices and members, are not values, and variables allow one continuous driver
//  21  :tags: 25.10
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: interface instantiated without parentheses
//  26  //   ERR2: constant index outside an interface instance array
//  27  //   ERR3: reference to a member that the interface does not declare
//  28  //   ERR4: interface instance used as an expression value
//  29  //   ERR5: interface variable driven by two continuous assignments
//  30
//  31  interface bus_if;
//  32    logic a;
//  33  endinterface
//  34
//  35  module m1;
//  36    // ERR1
//  37    bus_if u;
//  38  endmodule
//  39
//  40  module m2;
//  41    bus_if arr[4]();
//  42    // ERR2
//  43    assign arr[4].a = 1'b0;
//  44  endmodule
//  45
//  46  module m3;
//  47    bus_if u();
//  48    logic y;
//  49    // ERR3
//  50    assign y = u.b;
//  51  endmodule
//  52
//  53  module m4;
//  54    bus_if u();
//  55    logic y;
//  56    // ERR4
//  57    assign y = u;
//  58  endmodule
//  59
//  60  module m5;
//  61    bus_if u();
//  62    // ERR5
//  63    assign u.a = 1'b0;
//  64    assign u.a = 1'b1;
//  65  endmodule
//  66
//  67  module top;
//  68    m1 u1();
//  69    m2 u2();
//  70    m3 u3();
//  71    m4 u4();
//  72    m5 u5();
//  73  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class IfErrInstanceUseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.10--if_err_instance_use.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: bus_if u;
TEST_F(IfErrInstanceUseTest, InstanceWithoutParenthesesIsRejected) {
  EXPECT_NE(findEvent(EventType::CompInterfaceInstanceWithoutParentheses, "u", 37, 10), nullptr)
      << "line 37: an interface instance needs ()";
}

// ERR2: assign arr[4].a = 1'b0; with bus_if arr[4]()
TEST_F(IfErrInstanceUseTest, IndexOutOfRangeIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIndexOutOfRange, "arr[4]", 43, 10), nullptr) << "line 43: arr has indices 0..3";
}

// ERR3: assign y = u.b;
TEST_F(IfErrInstanceUseTest, UndeclaredMemberIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUnknownInterfaceMember, "b", 50, 16), nullptr) << "line 50: bus_if declares no b";
}

// ERR4: assign y = u;
TEST_F(IfErrInstanceUseTest, InstanceAsValueIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalExpressionContext, "u", 57, 14), nullptr)
      << "line 57: an interface instance is not a value";
}

// ERR5: assign u.a = 1'b0; assign u.a = 1'b1;
TEST_F(IfErrInstanceUseTest, TwoContinuousDriversIsRejected) {
  EXPECT_NE(findEvent(EventType::MultipleContAssign, "u.a", 63, 10), nullptr)
      << "lines 63-64: variable a has two continuous drivers";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
