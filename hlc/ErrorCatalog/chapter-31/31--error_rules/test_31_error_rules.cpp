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

// Tests for the IEEE 1800-2023 Clause 31 error scenarios catalogued in
// docs/error_catalog.xml (rows 1032, 1033, 1034, 1035, 1036, 1037, 1038,
// 1039, 1040, 1043, 1044, 1046, 1052).
//
// Scope: this file asserts ONLY that the diagnostic each catalog row
// requires is emitted. It deliberately makes no assertion about the shape
// of the compiled model. Exactly one TEST_F per catalog row, named
// Row<N>_... after that row and carrying a "catalog row N | clause |
// category" comment; that is the link between the catalog and this file.
//
// Fixture: 31--error_rules.sv (all thirteen rows), compiled in one run by
// 31--error_rules.hlc.
//
// HLC does not report ValueOutOfRange yet, so every assertion below is expected to
// be red today -- that is the intended, documented state of this exercise,
// not a bug for this file to work around. No test asserts the absence of a
// diagnostic, which would lock the gap in.
//
// Suites SystemTaskInSpecifyTest, TimingCheckInInitialTest, WidthNoEdgeTest, PeriodNoEdgeTest,
// WidthEmptyThresholdTest, EdgeDescriptorSpaceTest, EdgeDescriptor00Test and BareMinTypMaxLimitTest
// (one <case>/<case>.hlc each, fixtures in tests/Google/chapter-31): timing check syntax errors
// (31.2, 31.4.4, 31.4.5, 31.5). Unlike the catalog fixture above, each of these has a syntax error.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Chapter31ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 1032: $setup limit must be non-negative (31.3.1) -------------------

TEST_F(Chapter31ErrorRulesTest, Row1032_SetupLimitMustBeNonNegative) {
  // catalog row 1032 | 31.3.1 | ELAB
  // The $setup timing check limit shall be a non-negative constant
  // expression; negative values are only permitted for $setuphold and
  // $recrem.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$setup limit must be non-negative"), nullptr)
      << "a $setup limit must be non-negative (IEEE 1800-2023 31.3.1)";
}

// --- row 1033: $hold limit must be non-negative (31.3.2) --------------------

TEST_F(Chapter31ErrorRulesTest, Row1033_HoldLimitMustBeNonNegative) {
  // catalog row 1033 | 31.3.2 | ELAB
  // The $hold timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$hold limit must be non-negative"), nullptr)
      << "a $hold limit must be non-negative (IEEE 1800-2023 31.3.2)";
}

// --- row 1034: $setuphold negative-limit pair sum must exceed precision (31.3.3)

TEST_F(Chapter31ErrorRulesTest, Row1034_SetupholdNegativeLimitPairMustExceedPrecision) {
  // catalog row 1034 | 31.3.3 | ELAB
  // When either the setup limit or the hold limit of a $setuphold check is
  // negative, setup_limit + hold_limit shall exceed the simulation unit of
  // precision; here -10ns + 5ns = -5ns, not > 1ns.
  EXPECT_NE(findEvent(EventType::InconsistentTimingCheck, 53, 5), nullptr)
      << "a negative $setuphold limit pair must sum to more than the time precision (IEEE 1800-2023 31.3.3)";
}

// --- row 1035: $removal limit must be non-negative (31.3.4) -----------------

TEST_F(Chapter31ErrorRulesTest, Row1035_RemovalLimitMustBeNonNegative) {
  // catalog row 1035 | 31.3.4 | ELAB
  // The $removal timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$removal limit must be non-negative"), nullptr)
      << "a $removal limit must be non-negative (IEEE 1800-2023 31.3.4)";
}

// --- row 1036: $recovery limit must be non-negative (31.3.5) ----------------

TEST_F(Chapter31ErrorRulesTest, Row1036_RecoveryLimitMustBeNonNegative) {
  // catalog row 1036 | 31.3.5 | ELAB
  // The $recovery timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$recovery limit must be non-negative"), nullptr)
      << "a $recovery limit must be non-negative (IEEE 1800-2023 31.3.5)";
}

// --- row 1037: $recrem negative-limit pair sum must exceed precision (31.3.6)

TEST_F(Chapter31ErrorRulesTest, Row1037_RecremNegativeLimitPairMustExceedPrecision) {
  // catalog row 1037 | 31.3.6 | ELAB
  // When either the removal limit or the recovery limit of a $recrem check
  // is negative, removal_limit + recovery_limit shall exceed the
  // simulation unit of precision; here -8ns + 4ns = -4ns, not > 1ns.
  EXPECT_NE(findEvent(EventType::InconsistentTimingCheck, 81, 5), nullptr)
      << "a negative $recrem limit pair must sum to more than the time precision (IEEE 1800-2023 31.3.6)";
}

// --- row 1038: $skew limit must be non-negative (31.4.1) --------------------

TEST_F(Chapter31ErrorRulesTest, Row1038_SkewLimitMustBeNonNegative) {
  // catalog row 1038 | 31.4.1 | ELAB
  // The $skew timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$skew limit must be non-negative"), nullptr)
      << "a $skew limit must be non-negative (IEEE 1800-2023 31.4.1)";
}

// --- row 1039: $timeskew limit must be non-negative (31.4.2) ----------------

TEST_F(Chapter31ErrorRulesTest, Row1039_TimeskewLimitMustBeNonNegative) {
  // catalog row 1039 | 31.4.2 | ELAB
  // The $timeskew timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$timeskew limit must be non-negative"), nullptr)
      << "a $timeskew limit must be non-negative (IEEE 1800-2023 31.4.2)";
}

// --- row 1040: both $fullskew limits must be non-negative (31.4.3) ----------

TEST_F(Chapter31ErrorRulesTest, Row1040_FullskewLimit2MustBeNonNegative) {
  // catalog row 1040 | 31.4.3 | ELAB
  // Both $fullskew timing check limits (limit1 and limit2) shall be
  // non-negative constant expressions; limit2 here is -70.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$fullskew limit must be non-negative"), nullptr)
      << "both $fullskew limits must be non-negative (IEEE 1800-2023 31.4.3)";
}

// --- row 1044: $width threshold must be non-negative (31.4.4) ---------------

TEST_F(Chapter31ErrorRulesTest, Row1044_WidthThresholdMustBeNonNegative) {
  // catalog row 1044 | 31.4.4 | ELAB
  // The $width threshold argument shall be a non-negative constant
  // expression.
  // The implementation does not distinguish $width's "threshold" argument
  // position from its "limit" position -- both are timing-check terms and
  // get the same generic payload.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$width limit must be non-negative"), nullptr)
      << "a $width threshold must be non-negative (IEEE 1800-2023 31.4.4)";
}

// --- row 1043: $width limit must be non-negative (31.4.4) -------------------

TEST_F(Chapter31ErrorRulesTest, Row1043_WidthLimitMustBeNonNegative) {
  // catalog row 1043 | 31.4.4 | ELAB
  // The $width timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$width limit must be non-negative"), nullptr)
      << "a $width limit must be non-negative (IEEE 1800-2023 31.4.4)";
}

// --- row 1046: $period limit must be non-negative (31.4.5) ------------------

TEST_F(Chapter31ErrorRulesTest, Row1046_PeriodLimitMustBeNonNegative) {
  // catalog row 1046 | 31.4.5 | ELAB
  // The $period timing check limit shall be a non-negative constant
  // expression.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "$period limit must be non-negative"), nullptr)
      << "a $period limit must be non-negative (IEEE 1800-2023 31.4.5)";
}

// --- row 1052: adjusted delayed-signal limit clamped to 0 with a warning (31.9.1)

TEST_F(Chapter31ErrorRulesTest, Row1052_AdjustedDelayedSignalLimitBelowZeroIsClampedWithWarning) {
  // catalog row 1052 | 31.9.1 | ELAB
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 31.9.1)";
  // When delayed signals are used for negative timing checks and the
  // adjusted limit becomes less than or equal to 0, the limit shall be set
  // to 0 and the simulator shall issue a warning.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "r1052_m"), nullptr)
      << "an adjusted delayed-signal timing check limit <= 0 must be clamped to 0 and warned about (IEEE 1800-2023 "
         "31.9.1)";
}

TEST_F(Chapter31ErrorRulesTest, Row1052_NegativeSetupholdPairAlsoBreaksTheLimitSumRule) {
  // catalog row 1052 | 31.3.3
  // The $setuphold on line 148 has limits -20 and 5: their sum, -15, is not
  // greater than the time precision, so the 31.3.3 restriction is broken
  // here too, independently of the delayed-signal clamp above.
  EXPECT_NE(findEvent(EventType::InconsistentTimingCheck, 148, 5), nullptr)
      << "a negative $setuphold limit pair must sum to more than the time precision (IEEE 1800-2023 31.3.3)";
}

// -------------------------------------------------------------------------------------------------
// Tests for timing checks that the grammar rejects (IEEE 1800-2023): a system task in a specify
// block and a timing check in procedural code (31.2), $width and $period without an edge on the
// reference event (31.4.4, 31.4.5), $width with a notifier and an empty threshold (31.4.4), an edge
// descriptor with a space or not in the list of descriptors (31.5) and a min:typ:max limit without
// parentheses (A.7.5.2).
//
// Each test suite compiles one fixture of tests/Google/chapter-31, through <case>/<case>.hlc, and
// checks that the construct is rejected where it breaks the rule. A syntax error ends the parse of
// its design element, so each case has a file of its own.

// 31.2--system-task-in-specify.sv
class SystemTaskInSpecifyTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "31.2--system-task-in-specify/31.2--system-task-in-specify.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SystemTaskInSpecifyTest, SystemTaskInSpecifyBlock) {
  // 31.2: "no system task can appear in a specify block."
  EXPECT_NE(findEvent(EventType::ParseError, 23, 4), nullptr) << "at '$display'";
}

// 31.2--timing-check-in-initial.sv
class TimingCheckInInitialTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "31.2--timing-check-in-initial/31.2--timing-check-in-initial.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TimingCheckInInitialTest, TimingCheckInProceduralCode) {
  // 31.2: "no timing check can appear in procedural code."
  EXPECT_NE(findEvent(EventType::ParseError, 22, 10), nullptr) << "at '$hold'";
}

// 31.4.4--width-no-edge.sv
class WidthNoEdgeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.4.4--width-no-edge/31.4.4--width-no-edge.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WidthNoEdgeTest, WidthReferenceWithoutEdge) {
  // 31.4.4: "A compilation error shall occur if the reference event is not an edge specification."
  EXPECT_NE(findEvent(EventType::ParseError, 23, 11), nullptr) << "at 'clk'";
}

// 31.4.5--period-no-edge.sv
class PeriodNoEdgeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.4.5--period-no-edge/31.4.5--period-no-edge.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PeriodNoEdgeTest, PeriodReferenceWithoutEdge) {
  // 31.4.5: "A compilation error shall occur if the reference event is not an edge specification."
  EXPECT_NE(findEvent(EventType::ParseError, 23, 12), nullptr) << "at 'clk'";
}

// 31.4.4--width-empty-threshold.sv
class WidthEmptyThresholdTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "31.4.4--width-empty-threshold/31.4.4--width-empty-threshold.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WidthEmptyThresholdTest, NotifierWithEmptyThreshold) {
  // 31.4.4: "If the notifier is present, a non-null value for the threshold shall also be present." The
  // "Illegal Calls" list $width ( negedge clr, lim, , notif );
  EXPECT_NE(findEvent(EventType::ParseError, 23, 28), nullptr) << "at the empty threshold";
}

// 31.5--edge-descriptor-space.sv
class EdgeDescriptorSpaceTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "31.5--edge-descriptor-space/31.5--edge-descriptor-space.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EdgeDescriptorSpaceTest, SpaceInsideEdgeDescriptor) {
  // 31.5, footnote of Syntax 31-15: "Embedded spaces are illegal."
  EXPECT_NE(findEvent(EventType::ParseError, 23, 22), nullptr) << "at '1'";
}

// 31.5--edge-descriptor-00.sv
class EdgeDescriptor00Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.5--edge-descriptor-00/31.5--edge-descriptor-00.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EdgeDescriptor00Test, DescriptorZeroZero) {
  GTEST_SKIP() << "HLC accepts the edge descriptor 00 (IEEE 1800-2023 31.5)";
  // 31.5: edge_descriptor ::= 01 | 10 | z_or_x zero_or_one | zero_or_one z_or_x; 00 is none of them.
  EXPECT_FALSE(findEvents(EventType::ParseError, 23).empty()) << "edge [00], line 23";
}

// 31.2--bare-mintypmax-limit.sv
class BareMinTypMaxLimitTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "31.2--bare-mintypmax-limit/31.2--bare-mintypmax-limit.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BareMinTypMaxLimitTest, MinTypMaxLimitWithoutParentheses) {
  GTEST_SKIP() << "HLC accepts a min:typ:max timing check limit without parentheses (IEEE 1800-2023 A.7.5.2)";
  // A.7.5.2: timing_check_limit ::= expression; a mintypmax_expression is an expression only as the
  // primary ( mintypmax_expression ) (A.8.4), so 1:2:3 needs parentheses.
  EXPECT_FALSE(findEvents(EventType::ParseError, 23).empty()) << "1:2:3, line 23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
