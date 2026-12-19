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

// Tests for tests/Google/chapter-25/25.8--if_err_subroutines_params.sv
// Expected results follow IEEE 1800-2023 (25.8, 25.10, 6.20.4, 13.5, 23.10.2); they are not taken from any HLC
// log. Each error is checked with the event HLC defines for the rule, at the position of the offending code.
//
// What to check: see the ERR list in the source below.
// Checked:
//   - ERR1 line 49: u_tf.no_such_func() -- tf_if declares no such function -> CompUnknownInterfaceMember for
//     no_such_func
//   - ERR2 line 51: u_tf.twice(1, 2) -- 2 arguments to a 1-argument function -> CompTooManyArguments for twice
//   - ERR3 line 53: #(.W(8)) on a localparam -> CannotOverrideLocalParameter for W (a localparam cannot be
//     overridden, 6.20.4, 23.10.2.1)
//   - ERR4 line 55: #(.WIDTH(16)) -- p_if has no parameter WIDTH -> ElabUnknownParameterOverride for WIDTH
//   - ERR5 line 65: #(.B(5)) on a localparam of the parameter port list -> CannotOverrideLocalParameter for B
//     (6.20.4: a declaration after the localparam keyword in a parameter port list is local); lpp_if's B is a
//     local parameter and A is not, so the #(.A(5)) override on line 67 is legal
//   - ERR6 line 69: #(.W(8)) again, at another instance -> CannotOverrideLocalParameter for W there too
// Not checked:
//   - The diagnostics' wording; the LRM requires an error, not a particular message
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: if_err_subroutines_params
//  19  :description: illegal interface subroutine calls and parameter overrides
//  20  :should_fail_because: subroutine calls must match the interface declarations and only existing non-local parameters can be overridden
//  21  :tags: 25.8
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: call to a function the interface does not declare
//  26  //   ERR2: interface function called with too many arguments
//  27  //   ERR3: override of a localparam
//  28  //   ERR4: named override of a parameter that does not exist
//  29
//  30  interface tf_if;
//  31    function automatic int twice(int v);
//  32      return 2 * v;
//  33    endfunction
//  34  endinterface
//  35
//  36  interface lp_if;
//  37    localparam int W = 4;
//  38    logic [W-1:0] data;
//  39  endinterface
//  40
//  41  interface p_if #(parameter int W = 8);
//  42    logic [W-1:0] data;
//  43  endinterface
//  44
//  45  module top;
//  46    tf_if u_tf();
//  47    int r;
//  48    // ERR1
//  49    initial u_tf.no_such_func();
//  50    // ERR2
//  51    initial r = u_tf.twice(1, 2);
//  52    // ERR3
//  53    lp_if #(.W(8)) u3();
//  54    // ERR4
//  55    p_if #(.WIDTH(16)) u4();
//  56  endmodule
//  57
//  58  // ERR5: override of a localparam declared in a parameter port list
//  59  interface lpp_if #(parameter int A = 1, localparam int B = 2);
//  60    logic [A+B-1:0] d;
//  61  endinterface
//  62
//  63  module top2;
//  64    // ERR5
//  65    lpp_if #(.B(5)) u5();
//  66    // Legal: A is a parameter, not a local parameter
//  67    lpp_if #(.A(5)) u6();
//  68    // ERR6: the same override as ERR3, at another instance
//  69    lp_if #(.W(8)) u7();
//  70  endmodule
// clang-format on

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/parameter.h>

namespace hlc {

class IfErrSubroutinesParamsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_err_subroutines_params.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: initial u_tf.no_such_func();
TEST_F(IfErrSubroutinesParamsTest, UndeclaredFunctionIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUnknownInterfaceMember, "no_such_func", 49, 11), nullptr)
      << "line 49: tf_if declares no no_such_func";
}

// ERR2: initial r = u_tf.twice(1, 2);
TEST_F(IfErrSubroutinesParamsTest, TooManyArgumentsIsRejected) {
  EXPECT_NE(findEvent(EventType::CompTooManyArguments, "twice", 51, 29), nullptr)
      << "line 51: twice takes one argument";
}

// ERR3: lp_if #(.W(8)) u3();
TEST_F(IfErrSubroutinesParamsTest, LocalparamOverrideIsRejected) {
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "W", 53, 11), nullptr) << "line 53: W is a localparam";
}

// ERR5: lpp_if #(.B(5)) u5();
TEST_F(IfErrSubroutinesParamsTest, PortListLocalparamOverrideIsRejected) {
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "B", 65, 12), nullptr)
      << "line 65: B follows the localparam keyword in lpp_if's parameter port list";
}

// ERR6: lp_if #(.W(8)) u7();
TEST_F(IfErrSubroutinesParamsTest, RepeatedLocalparamOverrideIsRejected) {
  EXPECT_NE(findEvent(EventType::CannotOverrideLocalParameter, "W", 69, 11), nullptr)
      << "line 69: W is a localparam, as on line 53";
}

// lpp_if #(parameter int A = 1, localparam int B = 2): A may be overridden (line 67), B may not (6.20.4).
TEST_F(IfErrSubroutinesParamsTest, PortListLocalparamIsLocal) {
  const hldb::Interface *const lpp = hldb::findByDefName<hldb::Interface>("lpp_if", m_design->getAllInterfaces());
  ASSERT_NE(lpp, nullptr) << "interface lpp_if not found";
  const hldb::Parameter *const a = hldb::findByName<hldb::Parameter>("A", lpp->getParameters());
  ASSERT_NE(a, nullptr) << "parameter A not found";
  EXPECT_FALSE(a->getLocalParam()) << "A is declared with the parameter keyword";
  const hldb::Parameter *const b = hldb::findByName<hldb::Parameter>("B", lpp->getParameters());
  ASSERT_NE(b, nullptr) << "parameter B not found";
  EXPECT_TRUE(b->getLocalParam()) << "B is declared with the localparam keyword";
}

// ERR4: p_if #(.WIDTH(16)) u4();
TEST_F(IfErrSubroutinesParamsTest, UnknownParameterOverrideIsRejected) {
  // IEEE 1800-2023 Sec 23.10.2.2: the name of the parameter shall be the name specified in the instantiated
  // module, so p_if #(.WIDTH(16)) is an error (p_if has no WIDTH).
  EXPECT_NE(findEvent(EventType::ElabUnknownParameterOverride, "WIDTH", 55), nullptr)
      << "line 55: p_if has no parameter WIDTH";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
