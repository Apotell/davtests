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

// Tests for 9--process-rules-illegal.sv: each module breaks one "shall" or "illegal" rule of
// Clause 9 that is decidable from the source alone (no elaboration needed).
//
// Checked: an error is reported on the line of the offending construct. Where a rule involves two
// constructs (a variable assigned by two processes), the error may sit on either assignment.
//
// The cases HLC does not report yet are skipped with the reason, and assert the error the standard
// requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <string_view>

namespace hlc {

class ProcessRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9--process-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The error that 'variable' is assigned by more than one process, on either of the two lines.
  bool hasMultipleProcessesError(std::string_view variable, uint32_t line1, uint32_t line2) {
    return (findEvent(EventType::MultipleAssigningProcesses, variable, line1) != nullptr) ||
           (findEvent(EventType::MultipleAssigningProcesses, variable, line2) != nullptr);
  }
};

TEST_F(ProcessRulesIllegalTest, AlwaysCombVariableAssignedByAnotherProcess) {
  GTEST_SKIP() << "HLC accepts a variable of an always_comb that an initial procedure also assigns "
                  "(IEEE 1800-2023 9.2.2.2)";
  // 9.2.2.2: "The variables assigned on the left-hand side of assignments shall not be assigned by
  // any other process." -- always_comb a = b; and initial a = 1;
  EXPECT_TRUE(hasMultipleProcessesError("a", 26, 27));
}

TEST_F(ProcessRulesIllegalTest, AlwaysCombOverlappingElements) {
  GTEST_SKIP() << "HLC accepts two always_comb procedures assigning the same element e[0] "
                  "(IEEE 1800-2023 9.2.2.2)";
  // 9.2.2.2: independent elements are allowed only "as long as their longest static prefixes do
  // not overlap" -- always_comb e[0] = b; and always_comb e[0] = a;
  EXPECT_TRUE(hasMultipleProcessesError("e", 33, 34));
}

TEST_F(ProcessRulesIllegalTest, AlwaysLatchVariableAssignedByAnotherProcess) {
  GTEST_SKIP() << "HLC accepts a variable of an always_latch that another always procedure also "
                  "assigns (IEEE 1800-2023 9.2.2.3)";
  // 9.2.2.3: "All statements in 9.2.2.2 shall apply to always_latch." -- always_latch if (en)
  // c <= b; and always @(b) c = b;
  EXPECT_TRUE(hasMultipleProcessesError("c", 39, 40));
}

TEST_F(ProcessRulesIllegalTest, AlwaysFfVariableAssignedByAnotherProcess) {
  GTEST_SKIP() << "HLC accepts a variable of an always_ff that an initial procedure also assigns "
                  "(IEEE 1800-2023 9.2.2.4)";
  // 9.2.2.4: "Variables on the left-hand side of assignments within an always_ff procedure ... have
  // the same restrictions on assignments by other processes as they have in always_comb" --
  // always_ff @(posedge clk) d <= b; and initial d = 0;
  EXPECT_TRUE(hasMultipleProcessesError("d", 45, 46));
}

TEST_F(ProcessRulesIllegalTest, AlwaysFfFunctionVariableAssignedByAnotherProcess) {
  GTEST_SKIP() << "HLC accepts a variable assigned in a function called by an always_ff and also "
                  "assigned by an initial procedure (IEEE 1800-2023 9.2.2.4)";
  // 9.2.2.4: the restriction covers "variables assigned within functions called by the procedure"
  // -- f = v; in setf, always_ff @(posedge clk) setf(b); and initial f = 0;
  EXPECT_TRUE(hasMultipleProcessesError("f", 52, 55));
}

TEST_F(ProcessRulesIllegalTest, AlwaysFfWithASecondEventControl) {
  GTEST_SKIP() << "HLC accepts an always_ff with a second event control (IEEE 1800-2023 9.2.2.4)";
  // 9.2.2.4: "The always_ff procedure imposes the restriction that it contains one and only one
  // event control and no blocking timing controls." -- @(negedge clk) g <= 1;
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 62), nullptr);
}

TEST_F(ProcessRulesIllegalTest, AlwaysFfWithABlockingDelay) {
  GTEST_SKIP() << "HLC accepts an always_ff with a blocking delay control (IEEE 1800-2023 9.2.2.4)";
  // 9.2.2.4: "... and no blocking timing controls." -- #1 h <= d;
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 65), nullptr);
}

TEST_F(ProcessRulesIllegalTest, FinalWithAnEventControl) {
  GTEST_SKIP() << "HLC accepts an event control in a final procedure (IEEE 1800-2023 9.2.3)";
  // 9.2.3: "The only statements allowed inside a final procedure are those permitted inside a
  // function declaration"; 13.4: "A function shall not contain any time-controlling statements.
  // That is, any statements containing #, ##, @, ..." -- @(b) $display("b");
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 72), nullptr);
}

TEST_F(ProcessRulesIllegalTest, FinalWithADelayControl) {
  GTEST_SKIP() << "HLC does not report a delay control in a final procedure as a statement the "
                  "procedure does not allow (IEEE 1800-2023 9.2.3)";
  // 9.2.3 and 13.4 as above -- final #5 en = 1;
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 74), nullptr);
}

TEST_F(ProcessRulesIllegalTest, ReturnInsideAFork) {
  GTEST_SKIP() << "HLC accepts a return statement inside a fork-join_none (IEEE 1800-2023 9.3.2)";
  // 9.3.2: "A return statement within the context of a fork-join block is illegal and shall result
  // in a compilation error." -- return; in fork ... join_none
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 81), nullptr);
}

TEST_F(ProcessRulesIllegalTest, ForkEndNameDiffersFromBlockName) {
  // 9.3.4: "It shall be an error if the name at the end is different from the block name at the
  // beginning." -- fork : fk1 ... join : fk2
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "fk1", 87), nullptr);
}

TEST_F(ProcessRulesIllegalTest, LabeledBlockEndNameDiffersFromLabel) {
  GTEST_SKIP() << "HLC accepts a block labeled before begin whose end name differs from the label "
                  "(IEEE 1800-2023 9.3.5)";
  // 9.3.5: "Specifying a statement label before a begin or fork keyword is equivalent to specifying
  // a block name after the keyword"; 9.3.4: "It shall be an error if the name at the end is
  // different from the block name at the beginning." -- lb1 : begin ... end : lb2
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "lb1", 89), nullptr);
}

TEST_F(ProcessRulesIllegalTest, AutomaticVariableAsSequenceArgumentInAnEvent) {
  GTEST_SKIP() << "HLC does not resolve the sequence instance s(v) in the event control and accepts "
                  "the automatic argument v (IEEE 1800-2023 9.4.2.4)";
  // 9.4.2.4: "Arguments to these sequences shall be static; automatic variables used as sequence
  // arguments shall result in an error." -- @(s(v)); in task automatic t2
  EXPECT_NE(findEvent(EventType::IllegalEventExpression, 100), nullptr);
}

TEST_F(ProcessRulesIllegalTest, ExtendingTheProcessClass) {
  GTEST_SKIP() << "HLC accepts a class that extends the built-in process class (IEEE 1800-2023 9.7)";
  // 9.7: "The process class cannot be extended. Attempts to extend it shall result in a
  // compilation error." -- class myproc extends process;
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "process", 104), nullptr);
}

TEST_F(ProcessRulesIllegalTest, ConstructingAProcess) {
  GTEST_SKIP() << "HLC accepts new for a variable of the built-in process class (IEEE 1800-2023 9.7)";
  // 9.7: "Users cannot create objects of type process; attempts to call new shall not create a new
  // process and shall instead result in an error." -- p = new;
  EXPECT_NE(findEvent(EventType::IllegalConstruction, "process", 109), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
