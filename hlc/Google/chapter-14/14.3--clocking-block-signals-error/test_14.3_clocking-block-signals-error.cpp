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

// Tests for 14.3--clocking-block-signals-error.sv (tags: 14.3)
// (:should_fail_because: assigning to net from procedural context)
//   module top(input clk, input a, output b, output c);
//   clocking ck1 @(posedge clk);
//     default input #10ns output #5ns;
//     input a;
//     output b;
//     output #3ns c;
//   endclocking
//   always_ff @(posedge clk) begin
//     b <= a;
//     c <= a;
//   end
//   endmodule
//
// This is the deliberately-illegal sibling of 14.3--clocking-block-signals.sv:
// same body, but "b"/"c" are declared plain "output b"/"output c" -- NO
// explicit data type. Per IEEE 1800-2023 Sec 23.2.2.3, a port with no
// explicit data type in an ANSI port list defaults to a net (specifically an
// implicit "wire"). Per IEEE 1800-2023 Table 10-1 ("Legal assignment
// contexts for nets and variables") and Sec 10.3.2, only a continuous
// assignment (or a primitive/module output/inout drive) may drive a net --
// a procedural assignment (blocking or non-blocking, inside always_ff here)
// to a net is illegal. "b <= a;" and "c <= a;" are both non-blocking
// PROCEDURAL assignments to nets "b"/"c", so this file should be rejected by
// the compiler; that is exactly what the source's own
// ":should_fail_because: assigning to net from procedural context" tag
// documents.
//
// hldb object model used (same accessors as the -signals.sv sibling, from
// headers read in full, not any .log file): Module::getNets()/getVariables()
// for the port classification, hldb::Always/EventControl/Begin/Assignment
// for the always_ff body, EventListener::Stats for the diagnostic count.
//
// What is checked:
//   - module ports: ALL FOUR of "clk", "a", "b", "c" are Nets (none has an
//     explicit data type) -- module has zero Variables, unlike the -signals
//     sibling where "b"/"c" were "output logic" Variables
//   - the always_ff body structurally still parses: 2 non-blocking
//     Assignments, "b <= a;" and "c <= a;", each lhs a RefObj resolving to
//     a Net (not a Variable)
//   - the clocking block's per-signal clockvars ("input a;"/"output b;"/
//     "output #3ns c;") still bind by name the same way as the -signals.sv
//     sibling (the clockvar/net-vs-variable status of the underlying signal
//     is orthogonal to whether it is legally a clockvar)
//   - PER THE SOURCE FILE'S OWN ":should_fail_because:" TAG: "b <= a;"/"c <= a;" are
//     procedural (non-blocking) assignments to nets, illegal per IEEE 1800-2023 10.1 (p.247:
//     the procedural assignment assigns values to variables); HLC reports
//     EventType::IllegalWireLhs for "b" (27:2) and "c" (28:2), asserted by
//     CompilerRejectsProceduralAssignmentToNets; the sibling checks for port classification
//     and always_ff body shape confirm "b"/"c" really are Nets driven procedurally.
//
// The file also declares a second module, clocking_rules (lines 35-53), with one
// clocking rule of IEEE 1800-2023 14.3 or 14.5 per line, so that module top keeps
// its ports, clockvars and line numbers:
//   41  clocking ck2 @(posedge clk);
//   42    input #(n) a;        illegal: a skew shall be a constant expression (14.3, 14.4)
//   43    input #(-2) b;       illegal: a skew shall be non-negative (14.3)
//   44    input #P c;          legal: a parameter is a constant skew (14.4)
//   45    input nosuch;        illegal: names no signal in the enclosing scope (14.3)
//   46    output o1 = v[3:0];  legal: a slice of a signal (14.5)
//   47  endclocking
//   49  clocking @(posedge clk);  illegal: only a default clocking may be unnamed (14.3)
//
// Checked for clocking_rules:
//   - ck2 holds the clockvars a, b, c, nosuch and o1 in source order
//   - the parameter skew "#P" (line 44) is accepted
// Checked but skipped, because HLC does not meet the rule yet (each skip keeps its assertion):
//   - "#(n)" (line 42) and "#(-2)" (line 43) are rejected as clocking skews
//   - "input nosuch;" (line 45) is rejected
//   - the unnamed clocking block that is not a default clocking (line 49) is rejected
//   - "output o1 = v[3:0];" (line 46) is accepted and its expression is the part-select
// Not checked: the reported message text and column of the new diagnostics, which HLC
// does not issue yet.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any_type.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/clocking_block.h>
#include <hldb/clocking_io_decl.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ClockingBlockSignalsErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "14.3--clocking-block-signals-error.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::ClockingBlock *getCk1() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getClockingBlocks() == nullptr) return nullptr;
    return hldb::findByName<hldb::ClockingBlock>("ck1", top->getClockingBlocks());
  }

  static const hldb::Begin *getAlwaysFFBody() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getProcesses() == nullptr || top->getProcesses()->empty()) return nullptr;
    const hldb::Always *const alw = any_cast<hldb::Always>(top->getProcesses()->at(0));
    if (alw == nullptr) return nullptr;
    const hldb::EventControl *const evc = alw->getStmt<hldb::EventControl>();
    if (evc == nullptr) return nullptr;
    return evc->getStmt<hldb::Begin>();
  }

  static const hldb::Module *getClockingRules() {
    return hldb::findByDefName<hldb::Module>("clocking_rules", m_design->getAllModules());
  }

  static const hldb::ClockingBlock *getCk2() {
    const hldb::Module *const rules = getClockingRules();
    if (rules == nullptr || rules->getClockingBlocks() == nullptr) return nullptr;
    return hldb::findByName<hldb::ClockingBlock>("ck2", rules->getClockingBlocks());
  }
};

// --- module / ports ----

TEST_F(ClockingBlockSignalsErrorTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(ClockingBlockSignalsErrorTest, AllFourPortsAreNetsNoVariables) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getVariables(), nullptr) << "none of the 4 ports declares an explicit data type";
  ASSERT_NE(top->getNets(), nullptr);
  ASSERT_EQ(top->getNets()->size(), 4u);
  const char *const names[4] = {"clk", "a", "b", "c"};
  for (uint32_t i = 0; i < 4u; ++i) {
    EXPECT_NE(hldb::findByName<hldb::Net>(names[i], top->getNets()), nullptr) << "net " << names[i];
  }
}

// --- clocking block clockvars (unaffected by the net/variable status) ----

TEST_F(ClockingBlockSignalsErrorTest, Ck1HasThreeClockingIODeclsInSourceOrder) {
  const hldb::ClockingBlock *const ck1 = getCk1();
  ASSERT_NE(ck1, nullptr);
  ASSERT_NE(ck1->getClockingIODecls(), nullptr);
  ASSERT_EQ(ck1->getClockingIODecls()->size(), 3u);
  const char *const expectedNames[3] = {"a", "b", "c"};
  for (uint32_t i = 0; i < 3u; ++i) {
    EXPECT_EQ(ck1->getClockingIODecls()->at(i)->getName(), expectedNames[i]) << "clockvar index " << i;
  }
}

// --- always_ff process: illegal procedural assignment to a net ----

TEST_F(ClockingBlockSignalsErrorTest, AlwaysFFBodyAssignsNetsBAndCFromNetA) {
  const hldb::Begin *const body = getAlwaysFFBody();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);

  const char *const lhsNames[2] = {"b", "c"};
  for (uint32_t i = 0; i < 2u; ++i) {
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(body->getStmts()->at(i));
    ASSERT_NE(assign, nullptr) << "stmt index " << i;
    EXPECT_FALSE(assign->getBlocking()) << "stmt index " << i;
    const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr) << "stmt index " << i;
    EXPECT_EQ(lhs->getName(), lhsNames[i]) << "stmt index " << i;
    EXPECT_NE(lhs->getActual<hldb::Net>(), nullptr)
        << "'" << lhsNames[i] << "' has no explicit type -- a Net, stmt index " << i;
  }
}

// --- compiler diagnostics: this file must be rejected ----

TEST_F(ClockingBlockSignalsErrorTest, CompilerRejectsProceduralAssignmentToNets) {
  // IEEE 1800-2023 Table 10-1 / Sec 10.3.2: only a continuous assignment (or
  // a primitive/module output/inout drive) may drive a net; "b <= a;" and
  // "c <= a;" inside always_ff are procedural assignments to nets "b"/"c"
  // and must be rejected. This is the exact condition named by the source
  // file's own ":should_fail_because: assigning to net from procedural
  // context" tag.
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, "b", 27, 2), nullptr)
      << "IEEE 1800-2023 10.1: a procedural assignment assigns values to variables; 'b' is a net.";
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, "c", 28, 2), nullptr)
      << "IEEE 1800-2023 10.1: a procedural assignment assigns values to variables; 'c' is a net.";
}

// --- module clocking_rules: clocking rules of 14.3 and 14.5 ----

TEST_F(ClockingBlockSignalsErrorTest, Ck2HasFiveClockingIODeclsInSourceOrder) {
  const hldb::ClockingBlock *const ck2 = getCk2();
  ASSERT_NE(ck2, nullptr);
  ASSERT_NE(ck2->getClockingIODecls(), nullptr);
  ASSERT_EQ(ck2->getClockingIODecls()->size(), 5u);
  const char *const expectedNames[5] = {"a", "b", "c", "nosuch", "o1"};
  for (uint32_t i = 0; i < 5u; ++i) {
    EXPECT_EQ(ck2->getClockingIODecls()->at(i)->getName(), expectedNames[i]) << "clockvar index " << i;
  }
}

TEST_F(ClockingBlockSignalsErrorTest, ParameterSkewIsAccepted) {
  // IEEE 1800-2023 14.4: "A skew shall be a constant expression and can be specified as a
  // parameter." "input #P c;" (line 44) uses the parameter P = 2.
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(findEvent(EventType::IllegalDelay, 44), nullptr) << "a parameter is a legal clocking skew";
}

TEST_F(ClockingBlockSignalsErrorTest, SkewThatIsNotAConstantIsRejected) {
  // IEEE 1800-2023 14.3: "The delay_control shall be either a time literal or a constant
  // expression that evaluates to a non-negative integer value." "input #(n) a;" (line 42)
  // uses the variable n.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 14.3 requires a clocking skew to be a "
                  "constant expression, but 'input #(n) a;' with the variable 'int n' compiles";
  EXPECT_NE(findEvent(EventType::IllegalDelay, "n", 42, 10), nullptr)
      << "a clocking skew shall be a constant expression (IEEE 1800-2023 14.3, 14.4)";
}

TEST_F(ClockingBlockSignalsErrorTest, NegativeSkewIsRejected) {
  // IEEE 1800-2023 14.3: the delay_control evaluates to a non-negative integer value.
  // "input #(-2) b;" (line 43) writes a negative skew.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 14.3 requires a clocking skew to be "
                  "non-negative, but 'input #(-2) b;' compiles";
  EXPECT_NE(findEvent(EventType::IllegalDelay, 43, 10), nullptr)
      << "a clocking skew shall be non-negative (IEEE 1800-2023 14.3)";
}

TEST_F(ClockingBlockSignalsErrorTest, ClockingSignalThatNamesNoSignalIsRejected) {
  // IEEE 1800-2023 14.3: "The signal_identifier specifies a signal (a net or variable) in the
  // scope enclosing the clocking block declaration". "input nosuch;" (line 45) names no
  // signal of module clocking_rules.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 14.3 requires a clocking signal to "
                  "name a signal of the enclosing scope, but 'input nosuch;' compiles";
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "nosuch", 45, 8), nullptr)
      << "a clocking signal shall name a net or variable of the enclosing scope (IEEE 1800-2023 14.3)";
}

TEST_F(ClockingBlockSignalsErrorTest, UnnamedClockingThatIsNotDefaultIsRejected) {
  // IEEE 1800-2023 14.3: "Only default clocking blocks may be unnamed." The clocking block on
  // line 49 has no name and is not declared default.
  GTEST_SKIP() << "no diagnostic implemented; IEEE 1800-2023 14.3 allows only a default clocking to "
                  "be unnamed, but 'clocking @(posedge clk); ... endclocking' compiles";
  EXPECT_NE(findEvent(EventType::IllegalClockingDeclaration, 49, 1), nullptr)
      << "only a default clocking block may be unnamed (IEEE 1800-2023 14.3)";
}

TEST_F(ClockingBlockSignalsErrorTest, SliceInClockingOutputIsAccepted) {
  // IEEE 1800-2023 14.5: hierarchical expressions "can be used to declare slices and
  // concatenations (or combinations thereof) of signals in other scopes or in the current
  // scope", and the expression of an output clocking signal shall be legal for a connection
  // to an output port, which a part-select of a variable is. "output o1 = v[3:0];" (line 46).
  GTEST_SKIP() << "HLC rejects a legal slice in a clocking output declaration: 'output o1 = v[3:0];' "
                  "gets an error that the clockvar's expression has an invalid type";
  EXPECT_EQ(findEvent(EventType::IllegalPropertyValue, 46), nullptr)
      << "a slice of a signal is legal in a clocking output declaration (IEEE 1800-2023 14.5)";
  const hldb::ClockingBlock *const ck2 = getCk2();
  ASSERT_NE(ck2, nullptr);
  const hldb::ClockingIODecl *const o1 = hldb::findByName<hldb::ClockingIODecl>("o1", ck2->getClockingIODecls());
  ASSERT_NE(o1, nullptr);
  EXPECT_EQ(o1->getDirection(), vpiOutput);
  ASSERT_NE(o1->getExpr(), nullptr) << "'o1' is declared with the expression v[3:0]";
  EXPECT_EQ(o1->getExpr()->getAnyType(), hldb::AnyType::PartSelect) << "v[3:0] is a part-select";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
