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

// Suites UdpInModuleTest, UdpInProgramTest, UdpInInterfaceTest, UdpInPackageTest, UdpNoEndprimitiveTest
// and UdpNoInputTest (one <case>/<case>.hlc each, fixtures in tests/Google/chapter-29): UDP definitions
// that the grammar of Syntax 29-1 rejects -- placed inside a design element, or missing endprimitive or
// an input port (29.3, 29.3.1).
//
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

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

// -------------------------------------------------------------------------------------------------
// Tests for UDP definitions and instances that the grammar of Syntax 29-1 rejects: UDP definitions placed inside a
// design element, or missing endprimitive or an input port (29.3, 29.3.1).
//
// Each test suite compiles one fixture of tests/Google/chapter-29, through <case>/<case>.hlc, and
// checks that the construct is rejected where it breaks the rule. A syntax error ends the
// parse, so each case has a file of its own.

// 29.3--udp-in-module-err.sv
class UdpInModuleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp-in-module-err/29.3--udp-in-module-err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInModuleTest, DefinitionInsideAModule) {
  // 29.3: "They shall not appear between the keywords module...endmodule, program...endprogram,
  // interface...endinterface, or package...endpackage."
  EXPECT_NE(findEvent(EventType::ParseError, 25, 2), nullptr) << "at 'primitive'";
}

// 29.3--udp-in-program-err.sv
class UdpInProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp-in-program-err/29.3--udp-in-program-err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInProgramTest, DefinitionInsideAProgram) {
  // 29.3: a UDP definition shall not appear between program and endprogram.
  EXPECT_NE(findEvent(EventType::ParseError, 25, 2), nullptr) << "at 'primitive'";
}

// 29.3--udp-in-interface-err.sv
class UdpInInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3--udp-in-interface-err/29.3--udp-in-interface-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInInterfaceTest, DefinitionInsideAnInterface) {
  // 29.3: a UDP definition shall not appear between interface and endinterface.
  EXPECT_NE(findEvent(EventType::ParseError, 25, 2), nullptr) << "at 'primitive'";
}

// 29.3--udp-in-package-err.sv
class UdpInPackageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp-in-package-err/29.3--udp-in-package-err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpInPackageTest, DefinitionInsideAPackage) {
  // 29.3: a UDP definition shall not appear between package and endpackage.
  EXPECT_NE(findEvent(EventType::ParseError, 25, 2), nullptr) << "at 'primitive'";
}

// 29.3.1--udp-no-endprimitive-err.sv
class UdpNoEndprimitiveTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.1--udp-no-endprimitive-err/29.3.1--udp-no-endprimitive-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpNoEndprimitiveTest, MissingEndprimitive) {
  // 29.3.1: "The UDP definition shall be terminated by the keyword endprimitive."
  EXPECT_FALSE(findEvents(EventType::ParseError, 30).empty()) << "at 'module'";
}

// 29.3.1--udp-no-input-err.sv
class UdpNoInputTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.1--udp-no-input-err/29.3.1--udp-no-input-err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpNoInputTest, NoInputPort) {
  // 29.3.1: "UDPs have multiple input ports and exactly one output port"; Syntax 29-1: udp_port_list ::=
  // output_port_identifier , input_port_identifier { , input_port_identifier }.
  EXPECT_NE(findEvent(EventType::ParseError, 24, 21), nullptr) << "at ')'";
}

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
