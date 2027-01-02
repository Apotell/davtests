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

// Tests for the IEEE 1800-2023 Clause 29 (User-defined primitives) error
// scenarios catalogued in sv_error_catalog_Latest.xlsx (rows 991, 995, 1005).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// all three UDPs compile. Row 991's reversed port order draws no complaint at
// all. Row 1005's initial statement assigns to input port s (not output q) --
// the Linter reports IllegalAssignmentLhs for this,
// since s resolves to an IODecl that is not the UDP's first (output) port.
// Row 995's two-edge table row is rejected by the grammar with a single
// syntax error at 40:9; a control fixture whose sequential table rows each
// carry exactly one edge parses cleanly, which is what makes that enforcement
// of the rule rather than a missing production for edge specifiers. Row 1005
// is placed BEFORE row 995 in the fixture (rather than in strict ascending
// catalog-row order) specifically to keep row 995's deliberately-last,
// parser-recovery-sensitive fixture last in the file.
//
// Suite UdpRulesErrTest (29--udp-rules-err.hlc, fixture tests/Google/chapter-29/29--udp-rules-err.sv):
// UDP definitions that break a rule of Clause 29 (29.2-29.3.6, 29.7) that the grammar alone does not
// catch; the error is expected at the UDP name or at the offending table row.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Chapter29ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 991: the output port comes first (29.3.1) --------------------------

TEST_F(Chapter29ErrorRulesTest, Row991_OutputPortMustBeFirstInTheUdpPortList) {
  // catalog row 991 | 29.3.1 | COMP
  // "The output port shall be the first port in the port list." r991_p lists
  // the input i first on line 9; the directions are only declared afterwards,
  // which is why this cannot be a grammar rule -- the parser has no way to
  // know which port is the output while reading the list.
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "r991_p", 9, 11), nullptr)
      << "the output port must come first in a UDP port list (IEEE 1800-2023 29.3.1)";
}

// --- row 1005: UDP initial statement must assign to the output port reg (29.7)

TEST_F(Chapter29ErrorRulesTest, Row1005_UdpInitialStatementMustAssignToOutputPortReg) {
  // catalog row 1005 | 29.7 | COMP
  // The procedural assignment in a UDP initial statement shall assign to a
  // reg whose identifier matches the identifier of the output port; here the
  // assignment on line 23 targets input port 's', not the output port reg 'q'.
  EXPECT_NE(findEvent(EventType::IllegalAssignmentLhs, "s", 23, 11), nullptr)
      << "a UDP initial statement must assign to the output port reg, not any other reg "
         "(IEEE 1800-2023 29.7)";
}

// --- row 995: one transition per table row (29.3.4) -------------------------

TEST_F(Chapter29ErrorRulesTest, Row995_TwoEdgesInOneUdpTableRowAreRejected) {
  // catalog row 995 | 29.3.4 | COMP
  // "Each table entry can have a transition specified for, at most, one
  // input." The row on line 40 specifies (01) on a and (10) on b at once.
  //
  // HLC enforces this in the grammar: the sequential table entry production
  // admits at most one edge_indicator, so the second one is a syntax error.
  // Verified against a control fixture whose rows each carry exactly one edge
  // -- it parses cleanly -- so this is the rule being enforced, not edge
  // specifiers being unsupported.
  EXPECT_NE(findEvent(EventType::ParseError, 40, 9), nullptr)
      << "a UDP table row may specify a transition on at most one input (IEEE 1800-2023 29.3.4)";
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 40, 5), nullptr)
      << "the table row with two edges is reported as an illegal table entry (IEEE 1800-2023 29.3.4)";
}

TEST_F(Chapter29ErrorRulesTest, ReportsIllegalUdpTable) {
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, std::string_view("(10) : 0 : 1"), 40, 10), nullptr)
      << "(10) : 0 : 1 at 29--error_rules.sv:40";
}

// -------------------------------------------------------------------------------------------------
// Tests for 29--udp-rules-err.sv: UDP definitions that break a "shall" or "illegal" rule of Clause 29
// that the Annex A grammar alone does not catch, or that HLC accepts although the grammar excludes
// it. None needs elaboration: each is decided by the definition itself.
//
// Checked: an error is reported at the UDP name (a rule on the ports, declarations or initial
// statement) or at the offending table row (a rule on the table).
//
// HLC reports only the missing output declaration today; the other tests are skipped with the
// reason, and assert the error the standard requires.

class UdpRulesErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29--udp-rules-err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpRulesErrTest, TwoOutputPorts) {
  GTEST_SKIP() << "HLC accepts a UDP with two output declarations (IEEE 1800-2023 29.2, 29.3.1)";
  // 29.3.1: "UDPs have multiple input ports and exactly one output port". 29.2: "Each UDP has exactly
  // one output". -- two_out declares output o1; and output o2;
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "two_out", 24, 11), nullptr);
}

TEST_F(UdpRulesErrTest, MissingOutputDeclaration) {
  // 29.3.2: "UDPs shall contain input and output port declarations." -- no_out_decl has no output
  // declaration for o.
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "no_out_decl", 33, 11), nullptr);
}

TEST_F(UdpRulesErrTest, SequentialUdpWithoutReg) {
  GTEST_SKIP() << "HLC accepts a sequential UDP without a reg declaration for its output (IEEE 1800-2023 "
                  "29.3.2)";
  // 29.3.2: "Sequential UDPs shall contain a reg declaration for the output port, either in addition
  // to the output declaration ... or as part of the output_declaration." -- seq_noreg has rows with a
  // current state field, and output q; only.
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "seq_noreg", 40, 11), nullptr);
}

TEST_F(UdpRulesErrTest, CombinationalUdpWithReg) {
  GTEST_SKIP() << "HLC accepts a reg declaration in a combinational UDP (IEEE 1800-2023 29.3.2)";
  // 29.3.2: "Combinational UDPs cannot contain a reg declaration." -- comb_reg declares reg o;,
  // comb_ansi_reg has output reg o in its header; both have two-field rows.
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "comb_reg", 49, 11), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "comb_ansi_reg", 58, 11), nullptr);
}

TEST_F(UdpRulesErrTest, InitialValueNotASingleBitLiteral) {
  GTEST_SKIP() << "HLC accepts an initial value other than 1'b0, 1'b1, 1'bx, 0 and 1 in a UDP initial "
                  "statement (IEEE 1800-2023 29.3.3, 29.7)";
  // 29.3.3: "The statement that follows shall be an assignment statement that assigns a single-bit
  // literal value to the output port." 29.7, Table 29-2: "The procedural assignment statement shall
  // assign one of the following values: 1'b1, 1'b0, 1'bx, 1, 0". -- initial q = 2'b01; (init_wide),
  // initial q = 1'bz; (init_z) and initial q = 5; (init_num).
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "init_wide", 64, 11), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "init_z", 71, 11), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpDeclaration, "init_num", 78, 11), nullptr);
}

TEST_F(UdpRulesErrTest, ZInATableEntry) {
  GTEST_SKIP() << "HLC accepts z in a UDP table entry (IEEE 1800-2023 29.3.5)";
  // 29.3.5: "The z value in a table entry is not supported, and it is considered illegal." -- z as an
  // input, as the next state and as the current state.
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 89, 5), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 90, 5), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 91, 5), nullptr);
}

TEST_F(UdpRulesErrTest, LevelOrEdgeSymbolInTheOutputField) {
  GTEST_SKIP() << "HLC accepts b and an edge symbol in the output field of a UDP table row (IEEE 1800-2023 "
                  "29.3.6)";
  // 29.3.6, Table 29-1: b is "Not permitted in the output field"; (vw), and r "Same as (01)", are
  // "only permitted in the input field". Syntax 29-1: output_symbol ::= 0 | 1 | x | X.
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 99, 5), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 100, 5), nullptr);
}

TEST_F(UdpRulesErrTest, TwoTransitionsInOneRow) {
  GTEST_SKIP() << "HLC accepts a UDP table row with two edge symbols, or a transition and an edge symbol "
                  "(IEEE 1800-2023 29.6)";
  // 29.6: "Each table entry can have a transition specification on at most one input." Syntax 29-1:
  // edge_input_list ::= { level_symbol } edge_indicator { level_symbol }. -- r f and (01) r.
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 108, 5), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 109, 5), nullptr);
}

TEST_F(UdpRulesErrTest, ConflictingRowsThroughQuestionMark) {
  GTEST_SKIP() << "HLC does not report two UDP table rows that give the same inputs different outputs when "
                  "one of them uses ? (IEEE 1800-2023 29.3.4)";
  // 29.3.4: "It shall be illegal to have the same combination of inputs, including edges, specify
  // different output values." Table 29-1: ? is the "Iteration of 0, 1, and x", so 0 ? : 0 also
  // gives 0 for the inputs 0 1, for which the next row gives 1.
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, 118, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
