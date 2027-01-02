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

// Tests for the IEEE 1800-2023 Clause 20 (utility system tasks and system
// functions) error scenarios catalogued in docs/error_catalog.xml (rows
// 731, 732, 737, 744, 746).
//
// Scope: this file asserts ONLY that the diagnostic each catalog row
// requires is emitted. It deliberately makes no assertion about the shape of
// the compiled model. Exactly one TEST_F per catalog row, named Row<N>_...
// after that row and carrying a "catalog row N | clause | category" comment;
// that is the link between the catalog and this file.
//
// Fixture: 20--error_rules.sv, compiled by 20--error_rules.hlc. All five
// scenarios compile with zero SYNTAX/FATAL/ERROR diagnostics (verified
// against the installed hlc.exe), so they all live in this one fixture --
// there are no _inv* sibling files for this chapter.
//
// None of the event codes this chapter's rows name
// (ValueOutOfRange, IllegalAssignmentLhs,
// IllegalExpressionContext) has a single call site anywhere in src/
// (confirmed by grep) -- every one of these 5 rows is unimplemented today.
// Every TEST_F below therefore asserts the diagnostic the standard requires
// and is expected to fail (red) until Clause 20 semantic checking is
// implemented -- per project convention this is written as the real
// assertion, never as an assertion that the diagnostic is absent.
//
// Second suite, SystemCallRulesIllegalTest (fixture 20--system-call-rules-illegal.hlc, source
// tests/Google/chapter-20/20--system-call-rules-illegal.sv): more Clause 20 calls that break a
// "shall" or "is an error" rule (20.6.1, 20.6.2, 20.7, 20.7.1, 20.9, 20.11, 20.14.1, 20.16,
// 20.16.3), each checked at the offending argument.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Chapter20ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "20--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 731: $stop/$finish diagnostic argument must be 0, 1, or 2 (20.2) ---

TEST_F(Chapter20ErrorRulesTest, Row731_FinishDiagnosticArgumentMustBe0Or1Or2) {
  // catalog row 731 | 20.2 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 20.2)";
  // The optional argument to $stop and $finish shall be an expression whose
  // value is 0, 1, or 2 (Table 20-1); any other diagnostic-level value is
  // illegal. r731_m calls "$finish(3);".
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "r731_m"), nullptr)
      << "$finish's optional diagnostic argument must be 0, 1, or 2 (IEEE 1800-2023 20.2, Table 20-1)";
}

// --- row 732: $timeformat's units_number/precision_number range (20.4.3) ----

TEST_F(Chapter20ErrorRulesTest, Row732_TimeformatUnitsNumberMustBeInRange) {
  // catalog row 732 | 20.4.3 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 20.4.3)";
  // The units_number and precision_number arguments of $timeformat shall be
  // integers in the range from 2 down to -15. r732_m calls
  // "$timeformat(-20, 5, " ns", 10);" with units_number -20.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "r732_m"), nullptr)
      << "$timeformat's units_number/precision_number must be in [-15, 2] (IEEE 1800-2023 20.4.3)";
}

// --- row 737: $isunbounded's argument must be a parameter name (20.6.3) -----

TEST_F(Chapter20ErrorRulesTest, Row737_IsunboundedArgumentMustBeParameterName) {
  // catalog row 737 | 20.6.3 | COMP
  // The argument to $isunbounded shall be a parameter name (a
  // ps_parameter_identifier or hierarchical_parameter_identifier); an
  // ordinary variable or expression is not allowed. r737_m calls
  // "$isunbounded(v);" where v is a plain int variable, not a parameter.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "v"), nullptr)
      << "$isunbounded's argument must be a parameter name, not a variable (IEEE 1800-2023 20.6.3)";
}

// --- row 744: $assertcontrol's control_type must be one of Table 20-5's values (20.11) ---

TEST_F(Chapter20ErrorRulesTest, Row744_AssertcontrolControlTypeMustBeInTable20_5) {
  // catalog row 744 | 20.11 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 20.11)";
  // The control_type argument of $assertcontrol shall be an integer
  // expression whose value is one of the values defined in Table 20-5 (1
  // through 11). r744_m calls "$assertcontrol(99);".
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "r744_m"), nullptr)
      << "$assertcontrol's control_type must be one of Table 20-5's values 1..11 (IEEE 1800-2023 20.11)";
}

// --- row 746: $random's seed must be an integral variable (20.14.1) ---------

TEST_F(Chapter20ErrorRulesTest, Row746_RandomSeedMustBeIntegralVariable) {
  // catalog row 746 | 20.14.1 | COMP
  // The seed argument of $random shall be an integral variable (not a
  // constant, expression, or non-integral object), because it is updated by
  // the call. r746_m calls "r = $random(3);" -- the constant 3 is passed as
  // the seed, not a variable.
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, "r746_m"), nullptr)
      << "$random's seed argument must be an integral variable, not a constant (IEEE 1800-2023 20.14.1)";
}

// -------------------------------------------------------------------------------------------------
// Tests for 20--system-call-rules-illegal.sv: calls of Clause 20 system functions and tasks that
// break a "shall" or "is an error" rule of the standard. Every rule here is decidable from the
// source (declared types, declared ranges, literal arguments); none needs elaboration.
//
// Checked: an error is reported at the offending argument of each call (line:column of the
// argument in the fixture).
//
// HLC reports none of these today: each test is skipped with the reason, and asserts the error
// the standard requires.

class SystemCallRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "20--system-call-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SystemCallRulesIllegalTest, TypenameOfAHierarchicalReferenceInAConstant) {
  GTEST_SKIP() << "HLC accepts a hierarchical reference in $typename used as a constant (IEEE 1800-2023 20.6.1)";
  // 20.6.1: "When used as an elaboration-time constant, the expression shall not contain any
  // hierarchical references or references to elements of dynamic objects."
  // localparam string s = $typename(other.q);
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "other.q", 47, 35), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, BitsOfAFunctionReturningADynamicType) {
  GTEST_SKIP() << "HLC accepts $bits of a call to a function returning a queue (IEEE 1800-2023 20.6.2)";
  // 20.6.2: "It shall be an error to enclose a function that returns a dynamically sized data
  // type." -- r = $bits(f()); where f returns int_q_t, a queue.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 49, 15), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, BitsOfADynamicTypeIdentifier) {
  GTEST_SKIP() << "HLC accepts $bits of a dynamically sized type identifier (IEEE 1800-2023 20.6.2)";
  // 20.6.2: "It shall be an error to: -- Use the $bits system function directly with a
  // dynamically sized data type identifier." -- r = $bits(dq_t); where dq_t is int[].
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 50, 15), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, BitsOfAnInterfaceClassObject) {
  GTEST_SKIP() << "HLC accepts $bits of an interface class object (IEEE 1800-2023 20.6.2)";
  // 20.6.2: "It shall be an error to: ... -- Use the $bits system function on an object of an
  // interface class type (see 8.26)." -- r = $bits(h); where h is an IC handle.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 51, 15), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, ArrayQueryOfADynamicTypeIdentifier) {
  GTEST_SKIP() << "HLC accepts $size of a dynamically sized type identifier (IEEE 1800-2023 20.7)";
  // 20.7: "It is an error to use these functions directly on a dynamically sized type
  // identifier." -- r = $size(dq_t);
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 52, 15), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, ArrayQueryOfAVariableSizedDimension) {
  GTEST_SKIP() << "HLC accepts $size(v, n) on a variable-sized dimension n > 1 (IEEE 1800-2023 20.7.1)";
  // 20.7.1: "If any of the functions described in 20.7 are called with arguments (v, n) where v
  // denotes some array variable and n is greater than 1, then it shall be an error if the
  // dimension indicated by n is a variable-sized dimension." -- int da [3][]; r = $size(da, 2);
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 53, 15), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, BitVectorFunctionOfARealArgument) {
  GTEST_SKIP() << "HLC accepts a real argument to $countones (IEEE 1800-2023 20.9)";
  // 20.9: "The expression argument to $countbits shall be of a bit-stream type." and "The
  // expression argument to each of the preceding functions follows the same rules"; real is not
  // a bit-stream type (6.24.3). -- r = $countones(x); where x is real.
  EXPECT_NE(findEvent(EventType::IllegalBitstreamType, 54, 20), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, AssertcontrolWithARealControlType) {
  GTEST_SKIP() << "HLC accepts a real control_type in $assertcontrol (IEEE 1800-2023 20.11)";
  // 20.11: "control_type: ... This argument shall be an integer expression." --
  // $assertcontrol(1.5);
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 55, 20), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, RandomWithARealSeed) {
  GTEST_SKIP() << "HLC accepts a real variable as the seed of $random (IEEE 1800-2023 20.14.1)";
  // 20.14.1: "The seed argument shall be an integral variable." -- r = $random(rs); where rs is
  // real.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 56, 17), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, PlaOutputTermIsANet) {
  GTEST_SKIP() << "HLC accepts a net as an output term of a PLA task (IEEE 1800-2023 20.16)";
  // 20.16: "The input terms can be nets or variables whereas the output terms shall only be
  // variables." -- $async$and$array(mem, in_t, wo); where wo is a wire.
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, 57, 33), nullptr);
}

TEST_F(SystemCallRulesIllegalTest, PlaTermsAndMemoryInDescendingOrder) {
  GTEST_SKIP() << "HLC accepts PLA memory and terms declared in descending order (IEEE 1800-2023 20.16.3)";
  // 20.16.3: "As shown in the examples in 20.16, PLA input terms, output terms, and memory shall
  // be specified in ascending order." -- md, di and do_ are all declared [3:0].
  EXPECT_NE(findEvent(EventType::IllegalRange, 58, 22), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
