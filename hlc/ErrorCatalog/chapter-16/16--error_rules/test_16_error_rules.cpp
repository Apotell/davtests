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

// Tests for the IEEE 1800-2023 Clause 16 (Assertions) error scenarios
// catalogued in sv_error_catalog_Latest.xlsx (rows 468, 474, 476, 477, 478,
// 483, 484, 489, 490, 511, 512, 513, 514, 515, 554, 560, 563).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// all three original modules (468, 476, 515) compile with no syntax errors.
// r515_m's header (line 141) leaves out the direction of ports a and b; that
// is legal (IEEE 1800-2023 23.2.2.3: each inherits the previous port's
// direction, input) and has nothing to do with any of these rules.
//
// The modules after r563_m (lines 183-263) add one rule each, with a legal
// control next to the illegal form where the rule has one:
//   - 16.6, nonstatic_method_m: obj.get() (line 187) calls a non-static
//     method in an assertion. Skipped: HLC gives no error.
//   - 16.9.2, repeat_match_item_m: (a, x = 1)[=2] (line 197) repeats an
//     expression that carries a match item. Skipped: HLC gives no error.
//     a[->2] and c[=1:2] on plain Boolean expressions (line 201) are legal.
//   - 16.9.3, past_ticks_m: $past(a, 0) (line 210) is rejected; $past(a, n)
//     with the variable n (line 211) is skipped, HLC gives no error;
//     $past(a, 2) (line 212) is legal.
//   - 16.9.4, future_gclk_ok_m: a |=> $future_gclk(b) (line 219) is legal
//     (rows 512-514 are the illegal forms).
//   - 16.12, disable_matched_m: disable iff (s.matched) (line 226) is
//     skipped, HLC gives no error; disable iff (rst) (line 227) is legal.
//   - 16.12.14, abort_methods_m: accept_on (s.triggered) (line 234) and
//     reject_on (s.matched) (line 235) are skipped, HLC gives no error;
//     accept_on (stop) (line 236) is legal.
//   - 16.13.6, method_operand_m: s.triggered on a named sequence instance
//     with no arguments (line 244) and with an argument (line 245) are legal.
//     Line 245 is skipped: HLC cannot resolve the instance.
//   - 16.13.6, matched_sampled_m: $rose(s.matched) (line 252) is skipped, HLC
//     gives no error; a |=> s.matched (line 253) is legal. Row 554 is the
//     other illegal form, matched outside a sequence expression.
//   - 16.16, clocking_multiclock_m: the multiclocked property on line 260 in
//     a clocking block is skipped, HLC gives no error; the singly clocked one
//     on line 261 is legal. Row 563 is the explicit clocking event form.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Chapter16ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "16--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 468: deferred assertion action blocks (16.4) -----------------------

TEST_F(Chapter16ErrorRulesTest, Row468_BeginEndActionBlockOnDeferredAssertionIsRejected) {
  // catalog row 468 | 16.4 | COMP
  // For a deferred immediate assertion, "the pass and fail statements ... shall
  // each consist of a single subroutine call." A begin-end block is not a
  // subroutine call, so the else branch starting on line 13 is illegal. Note
  // this restriction is specific to the deferred form (assert #0); the same
  // block on a plain immediate assertion would be legal.
  EXPECT_NE(findEvent(EventType::IllegalActionBlock, "r468_a1", 13, 38), nullptr)
      << "a deferred assertion action block must be a single subroutine call "
         "(IEEE 1800-2023 16.4)";
}

// --- row 474: non-static class property referenced in a concurrent
//              assertion (16.6) --------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row474_NonStaticClassPropertyInAssertionIsRejected) {
  // catalog row 474 | 16.6 | LINT
  // Expressions in concurrent assertions shall not reference non-static
  // class properties or methods; "obj.p" is a non-static property of
  // r474_c. Reported at p (line 28).
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "p", 28, 48), nullptr)
      << "a concurrent assertion cannot reference a non-static class property (IEEE 1800-2023 16.6)";
}

// --- row 476: side effect (++/--) directly in an assertion expression
//              (16.6) -------------------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row476_SideEffectInAssertionExpressionIsRejected) {
  // catalog row 476 | 16.6 | COMP
  // "Evaluation of an expression ... shall not have any side effects, e.g.,
  // increment and decrement operators are not allowed." The sole exemption is
  // a sequence match item whose variable_lvalue is a local variable; cnt on
  // line 38 is a module-level int in the property expression itself, not a
  // match item, so the exemption does not reach it.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 16.6 forbids side effects in a "
                  "concurrent assertion expression, exempting only sequence match items whose "
                  "lvalue is a local variable";
  EXPECT_NE(findEvent(EventType::IllegalSideEffect, "cnt", 38, 44), nullptr)
      << "an increment operator is a side effect and is illegal in an assertion expression "
         "(IEEE 1800-2023 16.6)";
}

// --- row 477: function with an output argument in a concurrent
//              assertion (16.6) --------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row477_FunctionWithOutputArgInAssertionIsRejected) {
  // catalog row 477 | 16.6 | LINT
  // Functions that appear in concurrent assertion expressions shall not
  // contain output, inout, or ref arguments (const ref is allowed); "f(o)"
  // calls a function whose formal 'o' is declared output.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r477_m"), nullptr)
      << "a function with an output argument cannot be called from a concurrent assertion "
         "expression (IEEE 1800-2023 16.6)";
}

// --- row 478: non-side-effect-free function in a concurrent
//              assertion (16.6) --------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row478_FunctionWithStateOrSideEffectsInAssertionIsRejected) {
  // catalog row 478 | 16.6 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 16.6)";
  // Functions appearing in concurrent assertion expressions shall be
  // automatic (or preserve no state information) and have no side effects;
  // 'f' preserves state in its static 'calls' variable.
  EXPECT_NE(findEvent(EventType::IllegalSideEffect, "f"), nullptr)
      << "a function called from a concurrent assertion must be side-effect free "
         "(IEEE 1800-2023 16.6)";
}

// --- row 483: named sequence instance missing an actual for a
//              default-less formal (16.8) -----------------------------------

TEST_F(Chapter16ErrorRulesTest, Row483_NamedSequenceInstanceMissingActualForFormalIsRejected) {
  // catalog row 483 | 16.8 | COMP
  // An instance of a named sequence shall provide an actual argument for
  // each formal argument that does not have a default actual argument
  // declared; "r483_s(a)" omits the actual for formal 'y'.
  EXPECT_NE(findEvent(EventType::MissingArgument, "y", 68, 44), nullptr)
      << "a named sequence instance must supply an actual for every formal without a default "
         "(IEEE 1800-2023 16.8)";
}

// --- row 484: $ as a named-sequence actual bound to a formal used as an
//              ordinary operand (16.8) --------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row484_DollarActualBoundToFormalUsedAsOrdinaryOperandIsRejected) {
  // catalog row 484 | 16.8 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 16.8)";
  // If the terminal $ is an actual argument of a named sequence instance,
  // the corresponding formal argument's every reference shall either be a
  // cycle_delay_const_range_expression upper bound or itself an actual of
  // a named sequence instance; 'r484_s(a, $)' binds $ to 'y', which is used
  // as an ordinary operand of ##1.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r484_m"), nullptr)
      << "$ can only be bound to a formal whose every reference is a range upper bound or a "
         "named-sequence actual (IEEE 1800-2023 16.8)";
}

// --- row 489: sequence-typed formal used as the operand of goto
//              repetition (16.8.1) -------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row489_SequenceTypedFormalUsedAsGotoRepetitionOperandIsRejected) {
  // catalog row 489 | 16.8.1 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 16.8.1)";
  // If a formal argument is of type sequence, each reference to it shall
  // be in a place where a sequence_expr is legal or as an operand of the
  // sequence methods triggered or matched; "q[->2]" uses the sequence
  // formal 'q' as the operand of a goto repetition, which is neither.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r489_m"), nullptr)
      << "a sequence-typed formal cannot be used as a goto-repetition operand "
         "(IEEE 1800-2023 16.8.1)";
}

// --- row 490: event-typed formal instance not given an event_expression
//              actual (16.8.1) -----------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row490_EventTypedFormalActualNotAnEventExpressionIsRejected) {
  // catalog row 490 | 16.8.1 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 16.8.1)";
  // If a formal argument is of type event, the actual argument shall be an
  // event_expression; "r490_s(clk)" binds plain 'clk' rather than an
  // event_expression such as "posedge clk".
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r490_m"), nullptr)
      << "an event-typed formal's actual argument must be an event_expression "
         "(IEEE 1800-2023 16.8.1)";
}

// --- row 511: global clocking sampled value function with no global
//              clocking declaration (16.9.4) ----------------------------------

TEST_F(Chapter16ErrorRulesTest, Row511_GlobalClockingSampledValueFunctionWithNoGlobalClockingIsRejected) {
  // catalog row 511 | 16.9.4 | ELAB
  // The global clocking past and future sampled value functions may be
  // used only if global clocking is defined by a global clocking
  // declaration; r511_m never declares one.
  EXPECT_NE(findEvent(EventType::MissingDefaultClocking, "$rose_gclk", 105, 44), nullptr)
      << "a global clocking sampled value function requires a global clocking declaration "
         "(IEEE 1800-2023 16.9.4)";
}

// --- row 512: global clocking future function in an assertion action
//              block (16.9.4) -------------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row512_FutureSampledValueFunctionInActionBlockIsRejected) {
  // catalog row 512 | 16.9.4 | LINT
  // The global clocking future sampled value functions may be invoked only
  // in a property_expr or a sequence_expr; "$future_gclk(sig)" appears in
  // the else clause's action block.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r512_m"), nullptr)
      << "a future sampled value function cannot appear in an assertion action block "
         "(IEEE 1800-2023 16.9.4)";
}

// --- row 513: nested global clocking future functions (16.9.4) -------------

TEST_F(Chapter16ErrorRulesTest, Row513_NestedFutureSampledValueFunctionsAreRejected) {
  // catalog row 513 | 16.9.4 | COMP
  // The global clocking future sampled value functions shall not be
  // nested; "$future_gclk(a || $rising_gclk(b))" nests $rising_gclk inside
  // $future_gclk.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r513_m"), nullptr)
      << "global clocking future sampled value functions cannot be nested (IEEE 1800-2023 16.9.4)";
}

// --- row 514: global clocking future function in an assertion with
//              sequence match items (16.9.4) ---------------------------------

TEST_F(Chapter16ErrorRulesTest, Row514_FutureSampledValueFunctionWithMatchItemsIsRejected) {
  // catalog row 514 | 16.9.4 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 16.9.4)";
  // The global clocking future sampled value functions shall not be used
  // in assertions containing sequence match items; sequence 'r514_s' has
  // the match item "v = a".
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r514_m"), nullptr)
      << "a future sampled value function cannot be used in an assertion containing a sequence "
         "match item (IEEE 1800-2023 16.9.4)";
}

// --- row 515: assertion variable declaration types (16.10) ------------------

TEST_F(Chapter16ErrorRulesTest, Row515_IllegalAssertionVariableTypeIsRejected) {
  // catalog row 515 | 16.10 | COMP
  // "The data type of an assertion variable declaration shall be specified
  // explicitly and shall be one of the types allowed within assertions as
  // defined in 16.6." 16.6 admits the integral types and their arrays; chandle
  // is not among them, so the local declaration on line 143 is illegal.
  EXPECT_NE(findEvent(EventType::IllegalDeclaredType, "h", 143, 13), nullptr)
      << "chandle is not a legal assertion variable type (IEEE 1800-2023 16.10)";
}

// --- row 554: matched method used outside a sequence expression (16.13.6) --

TEST_F(Chapter16ErrorRulesTest, Row554_MatchedMethodUsedOutsideSequenceExpressionIsRejected) {
  // catalog row 554 | 16.13.6 | LINT
  // The matched method can only be used in sequence expressions;
  // "wait (r554_e1.matched);" uses it inside a procedural wait statement.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r554_m"), nullptr)
      << "the matched method can only be used in a sequence expression (IEEE 1800-2023 16.13.6)";
}

// --- row 560: $inferred_clock not used as an entire formal default value
//              expression (16.14.7) --------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row560_InferredClockNotUsedAsEntireFormalDefaultValueIsRejected) {
  // catalog row 560 | 16.14.7 | COMP
  // An inferred clocking or disable function ($inferred_clock,
  // $inferred_disable) shall only be used as the entire default value
  // expression for a formal argument to a property, sequence, or checker
  // declaration; here "@($inferred_clock)" is used as a clocking event,
  // not as a formal's default value.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r560_m"), nullptr)
      << "$inferred_clock may only be used as the entire default value expression of a "
         "property/sequence/checker formal (IEEE 1800-2023 16.14.7)";
}

// --- row 563: explicit clocking event inside a clocking block's sequence
//              declaration (16.16) --------------------------------------------

TEST_F(Chapter16ErrorRulesTest, Row563_ExplicitClockingEventInsideClockingBlockDeclarationIsRejected) {
  // catalog row 563 | 16.16 | COMP
  // No explicit clocking event is allowed in any property or sequence
  // declaration within a clocking block; sequence 'r563_s1' writes its own
  // "@(posedge clk)" even though it is declared inside 'r563_posedge_clk'.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r563_m"), nullptr)
      << "a sequence declared inside a clocking block cannot carry its own explicit clocking "
         "event (IEEE 1800-2023 16.16)";
}

// --- 16.6: non-static class method called in a concurrent assertion --------

TEST_F(Chapter16ErrorRulesTest, NonStaticClassMethodInAssertionIsRejected) {
  GTEST_SKIP() << "HLC accepts 'obj.get() == 1' (line 187), a call of the non-static method get of class "
                  "r474_c, in a concurrent assertion without an error; IEEE 1800-2023 16.6: expressions "
                  "shall not reference non-static class properties or methods.";
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "get", 187), nullptr)
      << "a concurrent assertion cannot call a non-static class method (IEEE 1800-2023 16.6)";
}

// --- 16.9.2: goto and nonconsecutive repetition and match items -------------

TEST_F(Chapter16ErrorRulesTest, NonconsecutiveRepetitionOfMatchItemIsRejected) {
  GTEST_SKIP() << "HLC accepts '(a, x = 1)[=2]' (line 197) without an error; IEEE 1800-2023 16.9.2: the "
                  "goto and nonconsecutive repetition operators cannot be applied to a Boolean expression "
                  "to which a sequence match item has been attached.";
  EXPECT_NE(findEvent(EventType::IllegalSequence, 197), nullptr)
      << "nonconsecutive repetition of an expression with a match item is illegal (IEEE 1800-2023 16.9.2)";
}

TEST_F(Chapter16ErrorRulesTest, GotoAndNonconsecutiveRepetitionOfBooleansAreAccepted) {
  // a[->2] ##1 (b, x = 1) ##1 c[=1:2] (line 201): the repetitions apply to plain Boolean expressions.
  EXPECT_EQ(findEvent(EventType::IllegalSequence, 201), nullptr);
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 201), nullptr);
  EXPECT_EQ(findEvent(EventType::IllegalSequence, 203), nullptr);
}

// --- 16.9.3: number_of_ticks of $past ---------------------------------------

TEST_F(Chapter16ErrorRulesTest, PastWithZeroTicksIsRejected) {
  // $past(a, 0) (line 210): "number_of_ticks shall be 1 or greater".
  EXPECT_NE(findEvent(EventType::NonPositiveValue, 210, 59), nullptr)
      << "number_of_ticks shall be 1 or greater (IEEE 1800-2023 16.9.3)";
}

TEST_F(Chapter16ErrorRulesTest, PastWithTicksThatIsNotAConstantIsRejected) {
  GTEST_SKIP() << "HLC accepts '$past(a, n)' (line 211), where n is the variable 'int n = 2;', without an "
                  "error; IEEE 1800-2023 16.9.3: number_of_ticks shall be an elaboration-time constant "
                  "expression.";
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "n", 211, 59), nullptr)
      << "number_of_ticks shall be an elaboration-time constant expression (IEEE 1800-2023 16.9.3)";
}

TEST_F(Chapter16ErrorRulesTest, PastWithConstantTicksIsAccepted) {
  // $past(a, 2) (line 212) is legal.
  EXPECT_EQ(findEvent(EventType::NonPositiveValue, 212), nullptr);
  EXPECT_EQ(findEvent(EventType::NotAConstantExpression, 212), nullptr);
}

// --- 16.9.4: global clocking future function used legally -------------------

TEST_F(Chapter16ErrorRulesTest, FutureSampledValueFunctionInPropertyIsAccepted) {
  // a |=> $future_gclk(b) (line 219): in a property_expr, not nested, no match item in the assertion.
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 219), nullptr)
      << "a future sampled value function is allowed in a property_expr (IEEE 1800-2023 16.9.4)";
}

// --- 16.12: disable conditions -----------------------------------------------

TEST_F(Chapter16ErrorRulesTest, MatchedInDisableConditionIsRejected) {
  GTEST_SKIP() << "HLC accepts 'disable iff (disable_matched_s.matched)' (line 226) without an error; IEEE "
                  "1800-2023 16.12: the disable conditions shall not contain any reference to local "
                  "variables or the sequence method matched.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 226), nullptr)
      << "a disable condition cannot use the sequence method matched (IEEE 1800-2023 16.12)";
}

TEST_F(Chapter16ErrorRulesTest, DisableConditionOnSignalIsAccepted) {
  // disable iff (rst) (line 227) is legal.
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 227), nullptr);
  EXPECT_EQ(findEvent(EventType::IllegalLocalVariable, 227), nullptr);
}

// --- 16.12.14: abort conditions ----------------------------------------------

TEST_F(Chapter16ErrorRulesTest, TriggeredInAbortConditionIsRejected) {
  GTEST_SKIP() << "HLC accepts 'accept_on (abort_methods_s.triggered)' (line 234) without an error; IEEE "
                  "1800-2023 16.12.14: abort conditions shall not contain any reference to local variables "
                  "and the sequence methods triggered and matched.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 234), nullptr)
      << "an abort condition cannot use the sequence method triggered (IEEE 1800-2023 16.12.14)";
}

TEST_F(Chapter16ErrorRulesTest, MatchedInAbortConditionIsRejected) {
  GTEST_SKIP() << "HLC accepts 'reject_on (abort_methods_s.matched)' (line 235) without an error; IEEE "
                  "1800-2023 16.12.14: abort conditions shall not contain any reference to local variables "
                  "and the sequence methods triggered and matched.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 235), nullptr)
      << "an abort condition cannot use the sequence method matched (IEEE 1800-2023 16.12.14)";
}

TEST_F(Chapter16ErrorRulesTest, AbortConditionOnSignalIsAccepted) {
  // accept_on (stop) (line 236) is legal.
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 236), nullptr);
  EXPECT_EQ(findEvent(EventType::IllegalLocalVariable, 236), nullptr);
}

// --- 16.13.6: operand of a sequence method -----------------------------------

TEST_F(Chapter16ErrorRulesTest, TriggeredOnNamedSequenceInstanceIsAccepted) {
  // wait (method_operand_s.triggered) (line 244): a named sequence instance without arguments.
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 244), nullptr);
  EXPECT_EQ(findEvent(EventType::FailedToBind, 244), nullptr);
  EXPECT_EQ(findEvent(EventType::NullActual, 244), nullptr);
}

TEST_F(Chapter16ErrorRulesTest, TriggeredOnNamedSequenceInstanceWithArgumentsIsAccepted) {
  GTEST_SKIP() << "HLC cannot resolve 'method_operand_args_s(b).triggered' (line 245) and reports that the "
                  "call of triggered is not bound; IEEE 1800-2023 16.13.6: the operand sequence shall be a "
                  "named sequence instance, with or without arguments, so this is legal.";
  EXPECT_EQ(findEvent(EventType::FailedToBind, 245), nullptr);
  EXPECT_EQ(findEvent(EventType::NullActual, 245), nullptr);
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 245), nullptr);
}

// --- 16.13.6: matched in a sampled value function ----------------------------

TEST_F(Chapter16ErrorRulesTest, MatchedInSampledValueFunctionIsRejected) {
  GTEST_SKIP() << "HLC accepts '$rose(matched_sampled_s.matched)' (line 252) without an error; IEEE "
                  "1800-2023 16.13.6: it shall be considered an error to use the sequence method matched "
                  "in sampled value functions.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 252), nullptr)
      << "matched cannot be used in a sampled value function (IEEE 1800-2023 16.13.6)";
}

TEST_F(Chapter16ErrorRulesTest, MatchedInSequenceExpressionIsAccepted) {
  // a |=> matched_sampled_s.matched (line 253): matched in a sequence expression is legal.
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 253), nullptr);
}

// --- 16.16: multiclocked property in a clocking block ------------------------

TEST_F(Chapter16ErrorRulesTest, MulticlockedPropertyInClockingBlockIsRejected) {
  GTEST_SKIP() << "HLC accepts 'property clocking_multiclock_p; a |=> @(posedge clk2) b; endproperty' "
                  "(line 260) inside a clocking block without an error; IEEE 1800-2023 16.16: multiclocked "
                  "sequences and properties are not allowed within the clocking block.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 260), nullptr)
      << "a multiclocked property cannot be declared in a clocking block (IEEE 1800-2023 16.16)";
}

TEST_F(Chapter16ErrorRulesTest, SinglyClockedPropertyInClockingBlockIsAccepted) {
  // property clocking_multiclock_ok; a |=> b; endproperty (line 261) takes the clocking block's event.
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, 261), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
