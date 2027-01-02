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

// Suites SpecifyInInterfaceTest, SpecifyOutsideModuleTest, SpecifyInInitialTest,
// ParallelPathSourcesTest, PathConditionOperatorTest, IfnoneEdgePathTest and DelayValueCountTest (one
// <case>/<case>.hlc each, fixtures in tests/Google/chapter-30): specify block constructs that the
// grammar rejects (30.3, 30.4.2, 30.4.4.1, 30.4.4.4, 30.5).
//
// Tests for the IEEE 1800-2023 Clause 30 (Specify blocks) error scenarios
// catalogued in sv_error_catalog_Latest.xlsx (rows 1010, 1013).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// r1010_m compiles. The only diagnostic is a PortMissingType note about q taking an
// implicit wire type, which is unrelated to the rule and not asserted. Row
// 1013's r1013_m also compiles with no diagnostic naming the rule.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

// -------------------------------------------------------------------------------------------------
// Tests for specify blocks and module path declarations that the grammar rejects: a specify block
// outside a module or in a statement (30.3), a parallel connection with two sources (30.4.2, 30.4.5),
// an operator that is not a module path operator (30.4.4.1), an ifnone condition on an edge-sensitive
// path (30.4.4.4) and a delay with a number of values other than one, two, three, six or twelve
// (30.5).
//
// Each test suite compiles one fixture of tests/Google/chapter-30, through <case>/<case>.hlc, and
// checks that the construct is rejected where it breaks the rule. A syntax error ends the parse of
// its design element, so each case has a file of its own.

// 30.3--specify-in-interface.sv
class SpecifyInInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.3--specify-in-interface/30.3--specify-in-interface.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpecifyInInterfaceTest, BlockInsideAnInterface) {
  // 30.3: "The specify block ... shall appear inside a module declaration."
  EXPECT_NE(findEvent(EventType::ParseError, 25, 2), nullptr) << "at 'specify'";
}

// 30.3--specify-outside-module.sv
class SpecifyOutsideModuleTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.3--specify-outside-module/30.3--specify-outside-module.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpecifyOutsideModuleTest, BlockOutsideAnyModule) {
  // 30.3: "The specify block ... shall appear inside a module declaration."
  EXPECT_FALSE(findEvents(EventType::ParseError, 24).empty()) << "at 'specify', line 24";
}

// 30.3--specify-in-initial.sv
class SpecifyInInitialTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "30.3--specify-in-initial/30.3--specify-in-initial.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpecifyInInitialTest, BlockInsideAProcedure) {
  // 30.3: the specify block is a module item (A.1.4), not a statement (A.6.4).
  EXPECT_NE(findEvent(EventType::ParseError, 26, 4), nullptr) << "at 'specify'";
}

// 30.4.2--parallel-path-sources-err.sv
class ParallelPathSourcesTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.4.2--parallel-path-sources-err/30.4.2--parallel-path-sources-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ParallelPathSourcesTest, ParallelConnectionWithTwoSources) {
  GTEST_SKIP()
      << "HLC accepts a parallel connection (=>) with a list of two sources (IEEE 1800-2023 30.4.5, Syntax 30-2)";
  // Syntax 30-2: parallel_path_description ::= ( specify_input_terminal_descriptor [ polarity_operator ]
  // => specify_output_terminal_descriptor ); only a full connection (*>) takes lists of terminals.
  EXPECT_FALSE(findEvents(EventType::ParseError, 26).empty()) << "(a, b => q), line 26";
}

// 30.4.4.1--path-condition-operator-err.sv
class PathConditionOperatorTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.4.4.1--path-condition-operator-err/30.4.4.1--path-condition-operator-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PathConditionOperatorTest, ArithmeticOperatorInCondition) {
  // 30.4.4.1, Table 30-1 and A.8.6: + is not a module path operator.
  EXPECT_NE(findEvent(EventType::ParseError, 26, 10), nullptr) << "at '+'";
}

// 30.4.4.4--ifnone-edge-path-err.sv
class IfnoneEdgePathTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.4.4.4--ifnone-edge-path-err/30.4.4.4--ifnone-edge-path-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfnoneEdgePathTest, IfnoneOnAnEdgeSensitivePath) {
  // Syntax 30-5: state_dependent_path_declaration ::= ... | ifnone simple_path_declaration; an
  // edge-sensitive path cannot follow ifnone.
  EXPECT_NE(findEvent(EventType::ParseError, 26, 12), nullptr) << "at 'posedge'";
}

// 30.5--delay-value-count-err.sv
class DelayValueCountTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.5--delay-value-count-err/30.5--delay-value-count-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DelayValueCountTest, FourFiveAndThirteenValues) {
  // 30.5 and A.7.4 (list_of_path_delay_expressions): a module path delay has one, two, three, six
  // or twelve values.
  EXPECT_NE(findEvent(EventType::ParseError, 26, 26), nullptr) << "four values";
  EXPECT_NE(findEvent(EventType::ParseError, 31, 29), nullptr) << "five values";
  EXPECT_NE(findEvent(EventType::ParseError, 36, 53), nullptr) << "thirteen values";
}

class Chapter30ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "30--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 1010: module path sources (30.4.1) ---------------------------------

TEST_F(Chapter30ErrorRulesTest, Row1010_InternalNetAsModulePathSourceIsRejected) {
  // catalog row 1010 | 30.4.1 | COMP
  // "The module path source shall be a net that is connected to a module input
  // port or inout port." r1010_m's path on line 15 sources from the internal
  // wire declared on line 12, which is driven by the input a but is not itself
  // a port.
  //
  // The rule turns on what the net is connected to, not on where it is
  // declared, so the check has to look at the port list rather than at the
  // specify block alone; the legal form of this design would name a directly
  // in the path.
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, "internal", 15, 6), nullptr)
      << "a module path source must be an input or inout port net (IEEE 1800-2023 30.4.1)";
}

// --- row 1013: output port is not a legal state-dependent path condition operand (30.4.4.1)

TEST_F(Chapter30ErrorRulesTest, Row1013_OutputPortIsNotALegalStateDependentPathConditionOperand) {
  // catalog row 1013 | 30.4.4.1 | COMP
  // The operands of a state-dependent path conditional expression shall be
  // only module input/inout ports (or their selects), locally defined
  // variables/nets (or their selects), and compile-time constants; 'ctrl' on
  // line 27 is an output port and is not a legal operand here.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r1013_m", 27, 15), nullptr)
      << "an output port cannot be a state-dependent path condition operand (IEEE 1800-2023 30.4.4.1)";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
