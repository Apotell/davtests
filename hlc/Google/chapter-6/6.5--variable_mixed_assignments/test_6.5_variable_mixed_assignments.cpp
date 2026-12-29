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

// Tests for 6.5--variable_mixed_assignments.sv (tags: 6.5,
// :should_fail_because: a variable driven by both a continuous assignment
// and a procedural assignment is illegal)
//   module top();
//     wire clk = 0;  int v;
//     assign v = 12;
//     always @(posedge clk) v <= ~v;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.5 "Nets and variables", p.90):
//   "it shall be an error to have multiple continuous assignments or a
//   mixture of procedural and continuous assignments writing to any term
//   in the expansion of the longest static prefix of a variable".
//   This file gives "v" BOTH a continuous assignment ("assign v = 12;")
//   AND a procedural assignment ("v <= ~v;" inside an always block) --
//   exactly the mixture this sentence forbids. "clk" is declared "wire",
//   a net type (IEEE 1800-2023 6.7.1), so "clk" is a Net; "int v" has no
//   net type, so "v" is a Variable (6.8).
//
// What is checked:
//   - module top exists, has exactly 1 Net "clk" (vpiWire, net declaration
//     assignment Constant "0", 6.7.1/10.3.1) and exactly 1 Variable "v"
//     (no declaration-time initializer)
//   - exactly 1 ContAssign: LHS RefObj "v" resolves via
//     getActual<hldb::Variable>() (NOT Net) to that same Variable, RHS is
//     Constant "12"
//   - exactly 1 Always process (vpiAlways): EventControl(@(posedge clk))
//     whose condition is a posedge Operation over RefObj "clk" (resolving
//     to the clk Net) -> Assignment "v <= ~v" (non-blocking; LHS RefObj
//     "v" resolves via getActual<hldb::Variable>(), NOT Net; RHS is a
//     bitwise-negation Operation whose single operand is RefObj "v")
//   - the mixed continuous and procedural assignment to "v" is reported
//     at the procedural assignment (line 22)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class VariableMixedAssignmentsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.5--variable_mixed_assignments.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(VariableMixedAssignmentsTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

// ---------------------------------------------------------------------------
// Declarations -- wire clk = 0 (Net) and int v (Variable, NOT Net)
// ---------------------------------------------------------------------------
TEST_F(VariableMixedAssignmentsTest, ModuleHasOneNetClk) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr) << "'wire clk' is a net-type keyword (IEEE 1800-2023 6.7)";
  ASSERT_EQ(top->getNets()->size(), 1u) << "expected exactly 1 net: 'clk'";
}

TEST_F(VariableMixedAssignmentsTest, ClkNetExists) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("clk", top->getNets()), nullptr) << "net 'clk' not found";
}

TEST_F(VariableMixedAssignmentsTest, ClkNetIsWireType) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const clk = hldb::findByName<hldb::Net>("clk", top->getNets());
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(clk->getNetType(), vpiWire);
}

// IEEE 1800-2023 6.7.1, 10.3.1: "wire clk = 0" is a net declaration assignment (an implicit
// continuous assignment), not an initial value.
TEST_F(VariableMixedAssignmentsTest, ClkNetDeclarationAssignmentIsZero) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const clk = hldb::findByName<hldb::Net>("clk", top->getNets());
  ASSERT_NE(clk, nullptr);
  EXPECT_TRUE(clk->getNetDeclAssign()) << "'wire clk = 0' has a net declaration assignment";
  const hldb::Constant *const value = clk->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "net 'clk' has no declaration assignment Constant";
  EXPECT_EQ(value->getDecompile(), std::string_view("0"));
}

TEST_F(VariableMixedAssignmentsTest, ModuleHasOneVariableV) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr)
      << "'int v' should be represented as a Variable (IEEE 1800-2023 6.8); if this is null, "
         "hldb likely misclassified 'v' as a Net instead";
  ASSERT_EQ(top->getVariables()->size(), 1u);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("v", top->getVariables());
  ASSERT_NE(v, nullptr) << "Variable 'v' not found";
}

TEST_F(VariableMixedAssignmentsTest, VariableHasNoInitialValue) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("v", top->getVariables());
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->getExpr(), nullptr) << "'int v' has no inline initializer";
}

// ---------------------------------------------------------------------------
// Continuous assignment -- assign v = 12
// ---------------------------------------------------------------------------
TEST_F(VariableMixedAssignmentsTest, ContAssignExists) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr) << "module has no continuous assignments";
  EXPECT_EQ(top->getContAssigns()->size(), 1u);
}

TEST_F(VariableMixedAssignmentsTest, ContAssignLhsResolvesToVariableVNotNet) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  const hldb::RefObj *const lhs = top->getContAssigns()->at(0)->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "ContAssign LHS is not a RefObj";
  EXPECT_EQ(lhs->getName(), "v");
  EXPECT_EQ(lhs->getActual<hldb::Net>(), nullptr)
      << "'v' must NOT resolve to a Net -- 'int' is a variable-type keyword (IEEE 1800-2023 6.7 "
         "does not list it)";
  EXPECT_NE(lhs->getActual<hldb::Variable>(), nullptr)
      << "ContAssign LHS RefObj 'v' should resolve to the Variable 'v'";
}

TEST_F(VariableMixedAssignmentsTest, ContAssignRhsIsConstant12) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  const hldb::Constant *const rhs = top->getContAssigns()->at(0)->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr) << "ContAssign RHS is not a Constant";
  EXPECT_EQ(rhs->getDecompile(), "12");
}

// ---------------------------------------------------------------------------
// Always block -- always @(posedge clk) v <= ~v
// ---------------------------------------------------------------------------
TEST_F(VariableMixedAssignmentsTest, AlwaysProcessExists) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr) << "module has no processes";
  EXPECT_EQ(top->getProcesses()->size(), 1u);
}

TEST_F(VariableMixedAssignmentsTest, AlwaysTypeIsAlways) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr) << "process is not an Always";
  EXPECT_EQ(always->getAlwaysType(), vpiAlways);
}

TEST_F(VariableMixedAssignmentsTest, AlwaysStmtIsEventControl) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  EXPECT_NE(always->getStmt<hldb::EventControl>(), nullptr) << "always body is not an EventControl";
}

TEST_F(VariableMixedAssignmentsTest, EventControlConditionIsPosedge) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Operation *const cond = ec->getCondition<hldb::Operation>();
  ASSERT_NE(cond, nullptr) << "EventControl condition is not an Operation";
  EXPECT_EQ(cond->getOpType(), vpiPosedgeOp) << "expected posedge operation (vpiPosedgeOp=39)";
}

TEST_F(VariableMixedAssignmentsTest, EventControlConditionOperandIsClk) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Operation *const cond = ec->getCondition<hldb::Operation>();
  ASSERT_NE(cond, nullptr);
  ASSERT_NE(cond->getOperands(), nullptr);
  ASSERT_EQ(cond->getOperands()->size(), 1u);
  const hldb::RefObj *const operand = dynamic_cast<const hldb::RefObj *>((*cond->getOperands())[0]);
  ASSERT_NE(operand, nullptr) << "posedge operand is not a RefObj";
  EXPECT_EQ(operand->getName(), "clk");
}

TEST_F(VariableMixedAssignmentsTest, PosedgeClkResolvesToNetClk) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Operation *const cond = ec->getCondition<hldb::Operation>();
  ASSERT_NE(cond, nullptr);
  ASSERT_NE(cond->getOperands(), nullptr);
  const hldb::RefObj *const clkRef = dynamic_cast<const hldb::RefObj *>((*cond->getOperands())[0]);
  ASSERT_NE(clkRef, nullptr);
  EXPECT_NE(clkRef->getActual<hldb::Net>(), nullptr) << "posedge operand RefObj 'clk' should resolve to the clk Net";
}

TEST_F(VariableMixedAssignmentsTest, EventControlStmtIsAssignment) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  EXPECT_NE(ec->getStmt<hldb::Assignment>(), nullptr) << "EventControl body is not an Assignment";
}

TEST_F(VariableMixedAssignmentsTest, ProceduralAssignmentIsNonBlocking) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Assignment *const assign = ec->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_FALSE(assign->getBlocking()) << "v <= ~v is a non-blocking assignment (<=), getBlocking() must be false";
}

TEST_F(VariableMixedAssignmentsTest, ProceduralAssignmentLhsResolvesToVariableVNotNet) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Assignment *const assign = ec->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "procedural assignment LHS is not a RefObj";
  EXPECT_EQ(lhs->getName(), "v");
  EXPECT_EQ(lhs->getActual<hldb::Net>(), nullptr) << "'v' must NOT resolve to a Net";
  EXPECT_NE(lhs->getActual<hldb::Variable>(), nullptr) << "'v' should resolve to the Variable 'v'";
}

TEST_F(VariableMixedAssignmentsTest, ProceduralAssignmentRhsIsBitwiseNeg) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Assignment *const assign = ec->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  const hldb::Operation *const rhs = assign->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr) << "procedural assignment RHS is not an Operation";
  EXPECT_EQ(rhs->getOpType(), vpiBitNegOp) << "expected bitwise negation (vpiBitNegOp=4)";
}

TEST_F(VariableMixedAssignmentsTest, BitwiseNegOperandIsV) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Always *const always = dynamic_cast<const hldb::Always *>(top->getProcesses()->at(0));
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const ec = always->getStmt<hldb::EventControl>();
  ASSERT_NE(ec, nullptr);
  const hldb::Assignment *const assign = ec->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  const hldb::Operation *const neg = assign->getRhs<hldb::Operation>();
  ASSERT_NE(neg, nullptr);
  ASSERT_NE(neg->getOperands(), nullptr);
  ASSERT_EQ(neg->getOperands()->size(), 1u);
  const hldb::RefObj *const operand = dynamic_cast<const hldb::RefObj *>((*neg->getOperands())[0]);
  ASSERT_NE(operand, nullptr) << "~v operand is not a RefObj";
  EXPECT_EQ(operand->getName(), "v");
}

// ---------------------------------------------------------------------------
// The actual point of this file: v is driven by BOTH assign and always
// ---------------------------------------------------------------------------
// IEEE 1800-2023 6.5: "it shall be an error to have multiple continuous assignments or a mixture of
// procedural and continuous assignments writing to any term in the expansion of the longest static
// prefix of a variable". Reported at the procedural assignment to v (line 22).
TEST_F(VariableMixedAssignmentsTest, CompilerRejectsMixedContinuousAndProceduralAssignment) {
  EXPECT_NE(findEvent(EventType::MultipleAssigningProcesses, "v", 22, 24), nullptr)
      << "IEEE 1800-2023 6.5: 'v' is written by a continuous assignment and by a procedural "
         "assignment, which the standard forbids.";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
