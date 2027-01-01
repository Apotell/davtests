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

// Tests for the IEEE 1800-2023 Clause 13 (Tasks and functions) error scenarios
// catalogued in sv_error_catalog_Latest.xlsx (rows 402, 404, 408, 420, 421,
// 432).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// 13--error_rules.sv compiles with no errors, no warnings and no syntax errors
// at all; every module is built. None of these six rules is checked in HLC
// today.
//
// Row 404 is the one row in this file whose rule has two halves that must be
// asserted together -- the warning on the bare call AND its absence on the
// void-cast call. Only the first half is written as an assertion here: an
// EXPECT_EQ(..., nullptr) on the second would, today, pass for the wrong
// reason (nothing is reported for either call), which is exactly the shape
// davtests.md warns against. When the diagnostic is implemented, the
// void-cast half needs adding at the same time.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/unit.h>

namespace hlc {

class Chapter13ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "13--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 402: function with output/inout/ref args outside a procedural
//              statement or in an event expression (13.4) -----------------

TEST_F(Chapter13ErrorRulesTest, Row402_FunctionWithOutputArgIllegalOutsideProceduralStatement) {
  // catalog row 402 | 13.4 | COMP
  // It shall be illegal to call a function with output, inout or (non-const)
  // ref arguments in an event expression, in an expression within a
  // procedural continuous assignment, or in an expression that is not
  // within a procedural statement. r402_m violates this twice: line 19's
  // "assign w = f(a);" (continuous assignment) and line 20's "always
  // @(f(a)) ;" (event expression).
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r402_m", 19, 14), nullptr)
      << "a function with an output argument cannot be called from a continuous assignment "
         "(IEEE 1800-2023 13.4)";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r402_m", 20, 12), nullptr)
      << "a function with an output argument cannot be called from an event expression "
         "(IEEE 1800-2023 13.4)";
}

// --- row 404: discarding a function's return value (13.4.1) -----------------

TEST_F(Chapter13ErrorRulesTest, Row404_DiscardedNonvoidReturnValueIsWarned) {
  // catalog row 404 | 13.4.1 | COMP
  // "It shall be legal to call a function as if it had no return value, but
  // then a warning shall be issued. To suppress the warning, the function call
  // can be cast to void." The bare call is on line 33; the void-cast call on
  // line 34 must stay silent, which is the negative half of the same rule.
  EXPECT_NE(findEvent(EventType::UnusedReturnValue, "f", 33, 5), nullptr)
      << "discarding a nonvoid function's return value must be warned (IEEE 1800-2023 13.4.1)";
}

// --- row 408: constant functions and argument directions (13.4.3) -----------

TEST_F(Chapter13ErrorRulesTest, Row408_ConstantFunctionWithOutputArgumentIsRejected) {
  // catalog row 408 | 13.4.3 | COMP
  // A constant function -- one called where a constant expression is required
  // -- shall not have output, inout or ref arguments. cf declares an output on
  // line 41 and is called from a localparam initializer on line 46, which is
  // what makes it a constant function call.
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "cf", 46, 18), nullptr)
      << "a constant function cannot have an output argument (IEEE 1800-2023 13.4.3)";
}

// --- row 420: function scheduling a post-return event outside an
//              initial/always/fork thread (13.4.4) -------------------------

TEST_F(Chapter13ErrorRulesTest, Row420_PostReturnEventSchedulingOutsideInitialAlwaysForkThread) {
  // catalog row 420 | 13.4.4 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 13.4.4)";
  // Calling a function that schedules an event that cannot become active
  // until after the function returns is allowed only from a thread created
  // by an initial procedure, an always procedure, or a fork from one of
  // those. r420_m's line 62, "bit y = watch_for_zero(stack);", calls it from
  // a variable initializer, which is none of those.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r420_m"), nullptr)
      << "a function scheduling a post-return event may only be called from an "
         "initial/always/fork thread (IEEE 1800-2023 13.4.4)";
}

// --- row 421: output/inout formal actual must be a valid procedural
//              assignment LHS (13.5) ---------------------------------------

TEST_F(Chapter13ErrorRulesTest, Row421_OutputFormalActualMustBeValidAssignmentLhs) {
  // catalog row 421 | 13.5 | COMP
  // If a subroutine formal argument is declared output or inout, the
  // corresponding expression in the call shall be restricted to an
  // expression valid on the left-hand side of a procedural assignment.
  // r421_m's line 72, "t(1 + 2);", binds an arithmetic expression to an
  // output formal.
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, "o", 72, 13), nullptr)
      << "an output formal's actual argument must be a valid assignment LHS (IEEE 1800-2023 13.5)";
}

// --- row 432: omitted arguments need defaults (13.5.3) ----------------------

TEST_F(Chapter13ErrorRulesTest, Row432_OmittedArgumentWithoutDefaultIsRejected) {
  // catalog row 432 | 13.5.3 | COMP
  // "If an unspecified argument is used for an argument that has no default
  // value, a compiler error shall be issued." read's formal k has no default;
  // line 83 omits every argument and line 84 leaves k's position empty.
  EXPECT_NE(findEvent(EventType::MissingArgument, "k", 83, 5), nullptr)
      << "calling read() omits k, which has no default value (IEEE 1800-2023 13.5.3)";
  EXPECT_NE(findEvent(EventType::MissingArgument, "k", 84, 5), nullptr)
      << "an empty argument position for k, which has no default value, is illegal "
         "(IEEE 1800-2023 13.5.3)";
}

// --- rules without a catalog row --------------------------------------------

TEST_F(Chapter13ErrorRulesTest, ValueReturnedFromVoidSubroutineIsRejected) {
  GTEST_SKIP() << "HLC accepts 'function void f1(int a); return a; endfunction' and 'task t1(); return 1; endtask'; "
                  "neither returns a value per IEEE 1800-2023 Sec 13.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::ReturnValueVoidFunction, "f1", 92), nullptr) << "function";
  EXPECT_NE(findEvent(EventType::ReturnValueVoidFunction, "t1", 93), nullptr) << "task";
}

TEST_F(Chapter13ErrorRulesTest, VoidFunctionAsExpressionIsRejected) {
  GTEST_SKIP() << "HLC accepts 'x = f2();' with the void function f2; the call of a void function is a statement per "
                  "IEEE 1800-2023 Sec 13.4.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 96), nullptr) << "assignment";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 97), nullptr) << "operand";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 98), nullptr) << "argument";
}

TEST_F(Chapter13ErrorRulesTest, HierarchicalReferenceIntoAutomaticSubroutineIsRejected) {
  GTEST_SKIP() << "HLC accepts '$display(t.a);' for 'task automatic t(); int a; ...'; items of an automatic subroutine "
                  "cannot be accessed hierarchically per IEEE 1800-2023 Sec 13.3.1 and 13.4.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 107), nullptr) << "variable of a task";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 108), nullptr) << "variable of a function";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 109), nullptr) << "argument of a function";
}

TEST_F(Chapter13ErrorRulesTest, NonblockingAssignmentToAutomaticVariableIsRejected) {
  // Sec 13.3.2: automatic variables "shall not be assigned values using
  // nonblocking assignments".
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, "a", 119), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, AutomaticVariableUsedAfterTheCallIsRejected) {
  GTEST_SKIP() << "HLC reports 'a <= 1;' for an automatic variable a, but accepts 'assign a = 1;', 'assign g = a;', "
                  "'force g = a;', 'g <= @(a) 1;' and '$monitor(a);'; none is legal per IEEE 1800-2023 Sec 13.3.2. Fix "
                  "pending.";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, "a", 120), nullptr) << "target of assign";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 121), nullptr) << "assign";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 122), nullptr) << "force";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 123), nullptr) << "event control";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 124), nullptr) << "$monitor";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 125), nullptr) << "$dumpvars";
}

TEST_F(Chapter13ErrorRulesTest, FunctionThatEnablesATaskIsRejected) {
  GTEST_SKIP() << "HLC accepts 'function void f1(); i = 0; t(); endfunction' with a task t; a function cannot enable a "
                  "task per IEEE 1800-2023 Sec 13.4. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 133), nullptr) << "statement";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 134), nullptr) << "block";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 135), nullptr) << "if";
}

TEST_F(Chapter13ErrorRulesTest, ConstantFunctionWithInoutOrRefArgumentIsRejected) {
  // Sec 13.4.3: a constant function "shall not have output, inout, or ref
  // arguments". Row 408 has the output argument.
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "by_reference", 153), nullptr) << "ref";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "both_ways", 154), nullptr) << "inout";
}

TEST_F(Chapter13ErrorRulesTest, ConstantFunctionWithIllegalContentIsRejected) {
  GTEST_SKIP()
      << "HLC checks only the arguments of a constant function, e.g. 'int v; function int reads(int a); return "
         "v; endfunction localparam P0 = reads(1);' is accepted; it is illegal per IEEE 1800-2023 Sec 13.4.3. "
         "Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "reads", 148), nullptr) << "module variable";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "hierarchical", 149), nullptr) << "hierarchical name";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "random", 150), nullptr) << "$random";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "forks", 151), nullptr) << "fork";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "schedules", 152), nullptr) << "nonblocking";
  EXPECT_NE(findEvent(EventType::IllegalConstantFunction, "generated", 157), nullptr) << "generate block";
}

TEST_F(Chapter13ErrorRulesTest, RecursiveMethodCallWithoutParenthesesIsRejected) {
  // Sec 13.5.5: "It shall be illegal to omit the parentheses in a directly
  // recursive nonvoid class function method call".
  EXPECT_NE(findEvent(EventType::MissingCallParentheses, "recursive", 169), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, NonvoidFunctionCallWithoutParenthesesIsRejected) {
  GTEST_SKIP() << "HLC accepts 'function int f(); ... x = f;'; the parentheses can be omitted only for a task, a void "
                  "function or a class method per IEEE 1800-2023 Sec 13.5. Fix pending.";
  EXPECT_NE(findEvent(EventType::MissingCallParentheses, "f", 166), nullptr) << "no arguments";
  EXPECT_NE(findEvent(EventType::MissingCallParentheses, "d", 167), nullptr) << "only defaults";
}

TEST_F(Chapter13ErrorRulesTest, ConstantForInoutArgumentIsRejected) {
  // Sec 13.5: an output or inout takes "an expression that is valid on the
  // left-hand side of a procedural assignment". Row 421 has the output.
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, 183), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, NetOrParameterForOutputArgumentIsRejected) {
  GTEST_SKIP() << "HLC accepts 'wire n; ... o(n);' for 'task o(output logic a)'; a net is not valid on the left-hand "
                  "side of a procedural assignment, so it is illegal per IEEE 1800-2023 Sec 13.5. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, 184), nullptr) << "net for an output";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, 185), nullptr) << "parameter for an output";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, 186), nullptr) << "net for an inout";
}

TEST_F(Chapter13ErrorRulesTest, TooManyArgumentsAreRejected) {
  GTEST_SKIP() << "HLC accepts 'x = one(1, 2);' for 'function int one(int a)'; every argument of a call corresponds to "
                  "one of the subroutine per IEEE 1800-2023 Sec 13.3 and 13.5. Fix pending.";
  EXPECT_NE(findEvent(EventType::TooManyArguments, "one", 187), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, DefaultInBodyDeclarationIsRejected) {
  GTEST_SKIP() << "HLC accepts 'task t4; input int y = 1; endtask'; defaults are allowed only in an ANSI style "
                  "declaration per IEEE 1800-2023 Sec 13.5.3. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalDefaultValue, 195), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, DefaultThatCannotBeResolvedIsRejected) {
  // Sec 13.5.3: "task t2 (output o = b) ; // illegal, b cannot be resolved".
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "nowhere", 196), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, NamedCallWithoutARequiredArgumentIsRejected) {
  // Sec 13.5.4: arguments without a default "shall be given, or the compiler
  // shall issue an error".
  EXPECT_NE(findEvent(EventType::MissingArgument, "b", 198), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, PositionalArgumentAfterNamedOneIsRejected) {
  // Sec 13.5.4: "all the positional arguments shall come before the named
  // arguments".
  EXPECT_NE(findEvent(EventType::ParseError, 205), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, RefWithAnotherDirectionIsRejected) {
  // Sec 13.5.2: "Combining ref with any other directional qualifier shall be
  // illegal."
  EXPECT_NE(findEvent(EventType::ParseError, 210), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, NonblockingAssignmentToRefArgumentIsRejected) {
  GTEST_SKIP()
      << "HLC accepts 'task automatic by_ref(ref int a); a <= 1; endtask'; a ref argument cannot be used where "
         "an automatic variable cannot, unless it is ref static, per IEEE 1800-2023 Sec 13.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, "a", 216), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, AutomaticVariableForRefStaticArgumentIsRejected) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the legal argument 'ref static int a', and not the automatic variable "
         "that is passed to it, which is illegal per IEEE 1800-2023 Sec 13.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "local_variable", 218), nullptr);
}

TEST_F(Chapter13ErrorRulesTest, OverrideSpecifierOnClassMethodIsLegal) {
  GTEST_SKIP()
      << "HLC reports a syntax error for the legal 'virtual function :extends void f();' in a derived class; a "
         "method can have these specifiers per IEEE 1800-2023 Sec 13.3 and 13.4. Fix pending.";
  const hldb::ClassDefn *const object = hldb::findByDefName<hldb::ClassDefn>("specifiers_m", m_unit->getClassDefns());
  ASSERT_NE(object, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Function>("f", object->getMethods()), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
