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
// Suites UdpInoutPortTest, UdpVectorInputTest, UdpVectorOutputTest, UdpTwoOutputNamesTest,
// UdpInitialCombinationalTest, UdpInitialBlockTest and UdpInitialDelayTest (one <case>/<case>.hlc
// each, fixtures in tests/Google/chapter-29): UDP port declarations and initial statements that the
// grammar of Syntax 29-1 rejects (29.3.1, 29.3.2, 29.7).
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

// -------------------------------------------------------------------------------------------------
// Tests for UDP definitions and instances that the grammar of Syntax 29-1 rejects: UDP port declarations and initial
// statements that break the rules of 29.3.1, 29.3.2 and 29.7.
//
// Each test suite compiles one fixture of tests/Google/chapter-29, through <case>/<case>.hlc, and
// checks that the construct is rejected where it breaks the rule. A syntax error ends the
// parse, so each case has a file of its own.

// 29.3.1--udp-inout-port-err.sv
class UdpInoutPortTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.1--udp-inout-port-err/29.3.1--udp-inout-port-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInoutPortTest, InoutPort) {
  // 29.3.1: "bidirectional inout ports are not permitted on UDPs."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 2), nullptr) << "at 'inout'";
}

// 29.3.1--udp-vector-input-err.sv
class UdpVectorInputTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.1--udp-vector-input-err/29.3.1--udp-vector-input-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpVectorInputTest, VectorInputPort) {
  // 29.3.1: "All ports of a UDP shall be scalar; vector ports are not permitted."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 8), nullptr) << "at '['";
}

// 29.3.1--udp-vector-output-err.sv
class UdpVectorOutputTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.1--udp-vector-output-err/29.3.1--udp-vector-output-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpVectorOutputTest, VectorOutputPort) {
  // 29.3.1: "All ports of a UDP shall be scalar; vector ports are not permitted."
  EXPECT_NE(findEvent(EventType::ParseError, 25, 9), nullptr) << "at '['";
}

// 29.3.2--udp-two-output-names-err.sv
class UdpTwoOutputNamesTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.2--udp-two-output-names-err/29.3.2--udp-two-output-names-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpTwoOutputNamesTest, TwoNamesInTheOutputDeclaration) {
  // 29.3.2: "The output port declaration begins with the keyword output, followed by one output port name."
  EXPECT_NE(findEvent(EventType::ParseError, 24, 32), nullptr) << "at 'o2'";
}

// 29.7--udp-initial-combinational-err.sv
class UdpInitialCombinationalTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.7--udp-initial-combinational-err/29.7--udp-initial-combinational-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInitialCombinationalTest, InitialStatementInACombinationalUdp) {
  // 29.3.2: "The initial value of the output port can be specified in an initial statement in a sequential UDP"; Syntax
  // 29-1: only sequential_body has a udp_initial_statement.
  EXPECT_NE(findEvent(EventType::ParseError, 27, 10), nullptr) << "the rows read as sequential rows";
}

// 29.7--udp-initial-block-err.sv
class UdpInitialBlockTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.7--udp-initial-block-err/29.7--udp-initial-block-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInitialBlockTest, BlockInAnInitialStatement) {
  // 29.7, Table 29-2: "Contents limited to one procedural assignment statement"; Syntax 29-1: udp_initial_statement ::=
  // initial output_port_identifier = init_val ;
  EXPECT_NE(findEvent(EventType::ReservedKeyword, 25, 10), nullptr) << "at 'begin'";
}

// 29.7--udp-initial-delay-err.sv
class UdpInitialDelayTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.7--udp-initial-delay-err/29.7--udp-initial-delay-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInitialDelayTest, DelayInAnInitialStatement) {
  // 29.7: "Delays are not permitted in a UDP initial statement."
  EXPECT_NE(findEvent(EventType::ParseError, 25, 10), nullptr) << "at '#1'";
}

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
