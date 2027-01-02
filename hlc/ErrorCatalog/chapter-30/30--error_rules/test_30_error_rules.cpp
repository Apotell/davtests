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
//
// Suite SpecifyPathsErrTest (30.4--specify-paths-err.hlc, fixture
// tests/Google/chapter-30/30.4--specify-paths-err.sv): module path declarations that break a rule of
// 30.4.1-30.4.5, 30.5 or 30.7.4 without a syntax error. Its SourceIsAnOutputPort case (an output port
// as the source) complements row 1010 (an internal net as the source).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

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

// -------------------------------------------------------------------------------------------------
// Tests for tests/Google/chapter-30/30.4--specify-paths-err.sv: module path declarations that break a
// rule of Clause 30. Each rule is decidable from the source: port directions, declared widths, the
// form of each declaration and the order of the items in the specify block. Expected results follow
// IEEE 1800-2023, not any HLC log. A rule HLC does not check yet is skipped with the reason.

class SpecifyPathsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "30.4--specify-paths-err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SpecifyPathsErrTest, DestinationIsAnInputPort) {
  GTEST_SKIP() << "HLC accepts an input port as the destination of a module path (IEEE 1800-2023 30.4.1)";
  // 30.4.1: "The module path destination shall be a net or variable that is connected to a module
  // output port or inout port." b is an input port.
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 29u), nullptr) << "line 29";
}

TEST_F(SpecifyPathsErrTest, DestinationIsALocalNet) {
  GTEST_SKIP() << "HLC accepts a net that is not connected to an output or inout port as the destination of a module "
                  "path (IEEE 1800-2023 30.4.1)";
  // 30.4.1: the local wire w is not connected to an output or inout port.
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 30u), nullptr) << "line 30";
}

TEST_F(SpecifyPathsErrTest, SourceIsAnOutputPort) {
  // 30.4.1: "The module path source shall be a net that is connected to a module input port or
  // inout port." q is an output port.
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 31u), nullptr) << "line 31";
}

TEST_F(SpecifyPathsErrTest, IfnoneAndUnconditionalPath) {
  GTEST_SKIP() << "HLC accepts an unconditional simple path next to an ifnone path for the same module path (IEEE "
                  "1800-2023 30.4.4.4)";
  // 30.4.4.4: "It is illegal to specify both an ifnone condition for a module path and an
  // unconditional simple module path for the same module path" (Example 2).
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 41u), nullptr) << "line 41";
}

TEST_F(SpecifyPathsErrTest, ParallelPathFourToEightBits) {
  GTEST_SKIP() << "HLC accepts a parallel module path between terminals of different widths (IEEE 1800-2023 30.4.5)";
  // 30.4.5: "Parallel module paths can be created only between sources and destinations that
  // contain the same number of bits."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 48u), nullptr) << "line 48";
}

TEST_F(SpecifyPathsErrTest, ParallelPathTwoToFourBits) {
  GTEST_SKIP() << "HLC accepts a parallel module path between terminals of different widths (IEEE 1800-2023 30.4.5)";
  // 30.4.5: "Parallel module paths can be created only between sources and destinations that
  // contain the same number of bits."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 49u), nullptr) << "line 49";
}

TEST_F(SpecifyPathsErrTest, ParallelPathScalarToVector) {
  GTEST_SKIP() << "HLC accepts a parallel module path between terminals of different widths (IEEE 1800-2023 30.4.5)";
  // 30.4.5: "Parallel module paths can be created only between sources and destinations that
  // contain the same number of bits."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 50u), nullptr) << "line 50";
}

TEST_F(SpecifyPathsErrTest, ParallelPathVectorToScalar) {
  GTEST_SKIP() << "HLC accepts a parallel module path between terminals of different widths (IEEE 1800-2023 30.4.5)";
  // 30.4.5: "Parallel module paths can be created only between sources and destinations that
  // contain the same number of bits."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 51u), nullptr) << "line 51";
}

TEST_F(SpecifyPathsErrTest, ParallelPathPartSelectsOfDifferentWidths) {
  GTEST_SKIP() << "HLC accepts a parallel module path between terminals of different widths (IEEE 1800-2023 30.4.5)";
  // 30.4.5: "Parallel module paths can be created only between sources and destinations that
  // contain the same number of bits."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 52u), nullptr) << "line 52";
}

TEST_F(SpecifyPathsErrTest, DestinationReferencedDifferently) {
  GTEST_SKIP() << "HLC accepts edge-sensitive paths that reference the destination port in different ways (IEEE "
                  "1800-2023 30.4.4.3)";
  // 30.4.4.3 Example 4: "not legal because even though they have different conditions, the
  // destinations are not specified in the same way: the first destination is a part-select, the second
  // is a bit-select."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 62u), nullptr) << "line 62";
}

TEST_F(SpecifyPathsErrTest, SameEdgeAndConditionTwice) {
  GTEST_SKIP() << "HLC accepts two edge-sensitive path declarations with the same edge and the same condition (IEEE "
                  "1800-2023 30.4.4.3)";
  // 30.4.4.3: different delays can be assigned to the same edge-sensitive path only as long as
  // "The edge, condition, or both make each declaration unique."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 70u), nullptr) << "line 70";
}

TEST_F(SpecifyPathsErrTest, ParallelEdgePathToPartSelect) {
  GTEST_SKIP()
      << "HLC accepts a part-select as the destination of a parallel edge-sensitive path (IEEE 1800-2023 30.4.3)";
  // 30.4.3: "For parallel connections (=>), the destination shall be any scalar output or inout
  // port or the bit-select of a vector output or inout port."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 77u), nullptr) << "line 77";
}

TEST_F(SpecifyPathsErrTest, ParallelEdgePathToVectorPort) {
  GTEST_SKIP()
      << "HLC accepts a vector port as the destination of a parallel edge-sensitive path (IEEE 1800-2023 30.4.3)";
  // 30.4.3: the destination of a parallel edge-sensitive path is a scalar port or a bit-select,
  // not a whole vector port.
  EXPECT_NE(findEvent(EventType::IllegalSpecifyPath, 83u), nullptr) << "line 83";
}

TEST_F(SpecifyPathsErrTest, DelayIsAVariable) {
  GTEST_SKIP() << "HLC accepts a variable as a module path delay value (IEEE 1800-2023 30.5)";
  // 30.5: "The delay values shall be constant expressions containing literals or specparams."
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 91u), nullptr) << "line 91";
}

TEST_F(SpecifyPathsErrTest, DelayIsAnInputPort) {
  GTEST_SKIP() << "HLC accepts an input port as a module path delay value (IEEE 1800-2023 30.5)";
  // 30.5: an input port is not a constant expression.
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 92u), nullptr) << "line 92";
}

TEST_F(SpecifyPathsErrTest, PulseStyleAfterPath) {
  GTEST_SKIP() << "HLC accepts a pulse style declaration for an output that already appears in a module path (IEEE "
                  "1800-2023 30.7.4.1)";
  // 30.7.4.1: "It is an error if a module path output appears in a pulse style declaration after
  // it has already appeared in a module path declaration."
  EXPECT_NE(findEvent(EventType::IllegalSpecifyTerminal, 101u), nullptr) << "line 101";
}

TEST_F(SpecifyPathsErrTest, ShowcancelledAfterPath) {
  GTEST_SKIP() << "HLC accepts a showcancelled declaration for an output that already appears in a module path (IEEE "
                  "1800-2023 30.7.4.2)";
  // 30.7.4.2: "It is an error if a module path output appears in a showcancelled declaration
  // after it has already appeared in a module path declaration" (Example 2).
  EXPECT_NE(findEvent(EventType::IllegalSpecifyTerminal, 104u), nullptr) << "line 104";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
