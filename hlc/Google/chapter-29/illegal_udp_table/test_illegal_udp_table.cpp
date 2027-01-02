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

// IEEE 1800-2023 Sec 29.3.4: a row whose inputs are all x shall specify an x output; the same
// combination of inputs shall not specify different outputs; and each row has one field per input.
// The other rows of p1 and the rows of the sequential p2 are legal.
// Arguments: illegal_udp_table.hlc
//
// Suites UdpNoCurrentStateTest, UdpDashOutputTest, UdpQueryOutputTest, UdpTransitionOutputTest,
// UdpCombinationalTransitionTest, UdpCombinationalEdgeTest and UdpThreeDelaysTest (one
// <case>/<case>.hlc each, fixtures in tests/Google/chapter-29): UDP table rows (29.3.4, 29.3.6) and
// UDP instance delays (29.8) that the grammar rejects.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalUdpTableTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_udp_table.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalUdpTableTest, ReportsAllXInputsWithoutXOutput) {
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, "x x : 1", 23, 5), nullptr) << "all-x inputs shall give an x output";
}

TEST_F(IllegalUdpTableTest, ReportsConflictingOutput) {
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, "0 1 : 0", 25, 5), nullptr) << "0 1 already gives 1";
}

TEST_F(IllegalUdpTableTest, ReportsWrongFieldCount) {
  EXPECT_NE(findEvent(EventType::IllegalUdpTable, "0 : 1", 26, 5), nullptr) << "p1 has two inputs";
}

// -------------------------------------------------------------------------------------------------
// Tests for UDP definitions and instances that the grammar of Syntax 29-1 rejects: UDP table rows that break the rules
// of 29.3.4 and 29.3.6, and a UDP instance with three delays (29.8).
//
// Each test suite compiles one fixture of tests/Google/chapter-29, through <case>/<case>.hlc, and
// checks that the construct is rejected where it breaks the rule. A syntax error ends the
// parse, so each case has a file of its own.

// 29.3.4--udp-no-current-state-err.sv
class UdpNoCurrentStateTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.4--udp-no-current-state-err/29.3.4--udp-no-current-state-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpNoCurrentStateTest, SequentialRowWithoutCurrentState) {
  // 29.3.4: "Sequential UDPs have an additional field inserted between the input fields and the output field. ... It is
  // delimited by colons."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 15), nullptr) << "at ';'";
}

// 29.3.6--udp-dash-output-err.sv
class UdpDashOutputTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.6--udp-dash-output-err/29.3.6--udp-dash-output-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpDashOutputTest, DashInACombinationalOutput) {
  // 29.3.6, Table 29-1: "-" is "Permitted only in the output field of a sequential UDP."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 8), nullptr) << "at '-'";
}

// 29.3.6--udp-query-output-err.sv
class UdpQueryOutputTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.6--udp-query-output-err/29.3.6--udp-query-output-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpQueryOutputTest, QuestionMarkInTheOutput) {
  // 29.3.6, Table 29-1: "?" is "Not permitted in output field."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 10), nullptr) << "at ';'";
}

// 29.3.6--udp-transition-output-err.sv
class UdpTransitionOutputTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.6--udp-transition-output-err/29.3.6--udp-transition-output-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpTransitionOutputTest, TransitionInTheOutput) {
  // 29.3.6, Table 29-1: "(vw)" is "only permitted in the input field."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 8), nullptr) << "at '('";
}

// 29.3.6--udp-combinational-transition-err.sv
class UdpCombinationalTransitionTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.6--udp-combinational-transition-err/29.3.6--udp-combinational-transition-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpCombinationalTransitionTest, TransitionInACombinationalRow) {
  // Syntax 29-1: combinational_entry ::= level_input_list : output_symbol ; (level symbols only); 29.4: the output "is
  // determined solely as a function of the current input states."
  EXPECT_NE(findEvent(EventType::ParseError, 26, 15), nullptr) << "at ';'";
}

// 29.3.6--udp-combinational-edge-err.sv
class UdpCombinationalEdgeTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.3.6--udp-combinational-edge-err/29.3.6--udp-combinational-edge-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpCombinationalEdgeTest, EdgeSymbolInACombinationalRow) {
  // Syntax 29-1: combinational_entry ::= level_input_list : output_symbol ; (level symbols only).
  EXPECT_NE(findEvent(EventType::ParseError, 26, 10), nullptr) << "at ';'";
}

// 29.8--udp-three-delays-err.sv
class UdpThreeDelaysTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "29.8--udp-three-delays-err/29.8--udp-three-delays-err.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UdpThreeDelaysTest, ThreeDelaysOnAnInstance) {
  // 29.8: "Only two delays may be specified because z is not supported for UDPs."
  EXPECT_NE(findEvent(EventType::ParseError, 32, 20), nullptr) << "at '('";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
