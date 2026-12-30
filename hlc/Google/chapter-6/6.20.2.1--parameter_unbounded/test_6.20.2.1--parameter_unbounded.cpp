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

// Spec-based validation of IEEE 1800-2023 Sec 6.20.2.1 unbounded parameter '$'.
// SV: tests/Google/chapter-6/6.20.2.1--parameter_unbounded.sv
//
//   parameter p = $;
//   wire clk = 0;
//   wire [31:0] a;
//   always @(posedge clk) a[0:p] = 23;
//
// -- Sec 6.20.2.1 construct under test ----
//
// The '$' token used as a parameter value represents an unbounded value.
// It is represented as a Constant with vpiConstType = vpiUnbounded (11) and
// vpiDecompile = "$".
//
// The fixture is illegal twice over (it should fail to compile):
//   * Sec 6.20.7: "A parameter to which $ is assigned may be used only where
//     $ may be specified as a literal constant"; a vector part-select bound is
//     not such a context, so 'a[0:p]' is illegal.
//   * Sec 6.5: "A net cannot be procedurally assigned"; 'a[0:p] = 23' in an
//     always block assigns part of the net 'a'.
// Both errors are expected (skipped: HLC reports neither). The model checks
// below describe how the source is represented, which holds either way.
//
// -- HLDB tree (from log) ----
//
//   Module name:top
//   |-- vpiParameter (1 item)
//   |   `-- Parameter name:p
//   |       |-- vpiTypespec  RefTypespec -> LogicTypespec
//   |       `-- vpiExpr  Constant  (the default value)
//   |           |-- vpiTypespec  RefTypespec -> StringTypespec
//   |           |-- vpiConstType: unbounded (11)
//   |           `-- vpiDecompile: "$"
//   |-- vpiNet (2 items)
//   |   |-- Net name:clk  vpiNetType:wire(1)
//   |   |   `-- vpiValue  Constant("0", uIntConst=9)
//   |   `-- Net name:a    vpiNetType:wire(1)
//   |       `-- vpiTypespec  LogicTypespec  vpiRange [31:0]
//   `-- vpiProcess (1 item)
//       `-- Always  vpiAlwaysType:always(1)
//           `-- vpiStmt  EventControl
//               |-- vpiCondition  Operation { posedgeOp(39) }
//               |   `-- operands[0]  RefObj("clk")
//               `-- vpiStmt  Assignment (blocking)
//                   |-- vpiLhs  PartSelect name:a[0:p]
//                   |   |-- vpiPrefix  RefObj name:a -> Net name:a
//                   |   `-- vpiRange  Range
//                   |       |-- vpiLeftRange   Constant("0", uIntConst=9)
//                   |       `-- vpiRightRange  RefObj name:p -> Parameter name:p
//                   `-- vpiRhs  Constant("23", uIntConst=9)
//
// -- VPI constants ----
//   vpiPosedgeOp  = 39
//   vpiIntConst   =  7
//   vpiUnbounded  = 11   (the '$' unbounded value)
//   vpiWire       =  1   (net type)
//   vpiAlways     =  1   (always type)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/array_typespec.h>
#include <hldb/assert_stmt.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/if_stmt.h>
#include <hldb/initial.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/process_stmt.h>
#include <hldb/property_spec.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>

#include <string>

namespace hlc {

class ParameterUnboundedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.20.2.1--parameter_unbounded.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ----
// Helpers
// ----

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Net *getNet(const hldb::Design *d, std::string_view name) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getNets()) return nullptr;
  return hldb::findByName<hldb::Net>(name, m->getNets());
}

static const hldb::Parameter *getParameter(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>("p", m->getParameters());
}

static const hldb::Always *getAlways(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getProcesses() || m->getProcesses()->empty()) return nullptr;
  return any_cast<const hldb::Always *>((*m->getProcesses())[0]);
}

static const hldb::EventControl *getEventControl(const hldb::Design *d) {
  const auto *al = getAlways(d);
  if (!al) return nullptr;
  return al->getStmt<hldb::EventControl>();
}

static const hldb::Assignment *getAssignment(const hldb::Design *d) {
  const auto *ec = getEventControl(d);
  if (!ec) return nullptr;
  return ec->getStmt<hldb::Assignment>();
}

static const hldb::PartSelect *getPartSelect(const hldb::Design *d) {
  const auto *asgn = getAssignment(d);
  if (!asgn) return nullptr;
  return asgn->getLhs<hldb::PartSelect>();
}

// ===========================================================================
// Module
// ===========================================================================

TEST_F(ParameterUnboundedTest, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

// ===========================================================================
// Parameter -- 'parameter p = $'
// ===========================================================================

TEST_F(ParameterUnboundedTest, Parameter_Collection_HasOneEntry) {
  const auto *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getParameters(), nullptr);
  EXPECT_EQ(m->getParameters()->size(), 1u) << "one parameter declaration ('p') expected";
}

TEST_F(ParameterUnboundedTest, Parameter_p_Exists) {
  EXPECT_NE(getParameter(m_design), nullptr) << "Parameter named 'p' not found";
}

TEST_F(ParameterUnboundedTest, Parameter_p_HasLogicTypespec) {
  const hldb::Parameter *p = getParameter(m_design);
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getTypespec(), nullptr);
  EXPECT_NE(p->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr)
      << "'parameter p' with no explicit type must use LogicTypespec";
}

TEST_F(ParameterUnboundedTest, Parameter_Expr_IsConstant) {
  const hldb::Parameter *pa = getParameter(m_design);
  ASSERT_NE(pa, nullptr);
  EXPECT_NE(pa->getExpr<hldb::Constant>(), nullptr) << "Parameter value ('$') must be a Constant node";
}

TEST_F(ParameterUnboundedTest, Parameter_Expr_IsUnbounded) {
  // Sec 6.20.2.1: '$' is the unbounded value; HLC represents it as a
  // Constant with vpiConstType = vpiUnbounded (11).
  const hldb::Parameter *pa = getParameter(m_design);
  ASSERT_NE(pa, nullptr);
  const hldb::Constant *c = pa->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), 11) /* vpiUnbounded */
      << "Sec 6.20.2.1: '$' must have vpiConstType = vpiUnbounded (11)";
}

TEST_F(ParameterUnboundedTest, Parameter_Rhs_ValueIsDollar) {
  // The decompile/string representation of the unbounded value is "$".
  const hldb::Parameter *pa = getParameter(m_design);
  ASSERT_NE(pa, nullptr);
  const hldb::Constant *c = pa->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getValue()), "$") << "Sec 6.20.2.1: unbounded '$' constant must have value \"$\"";
}

// ===========================================================================
// Nets -- wire clk, wire [31:0] a
// ===========================================================================

TEST_F(ParameterUnboundedTest, Net_Collection_HasTwoEntries) {
  const auto *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getNets(), nullptr);
  EXPECT_EQ(m->getNets()->size(), 2u) << "two nets expected: 'clk' and 'a'";
}

TEST_F(ParameterUnboundedTest, Net_clk_Exists) { EXPECT_NE(getNet(m_design, "clk"), nullptr) << "net 'clk' not found"; }

TEST_F(ParameterUnboundedTest, Net_clk_IsWire) {
  const auto *net = getNet(m_design, "clk");
  ASSERT_NE(net, nullptr);
  EXPECT_EQ(net->getNetType(), vpiWire) << "'wire clk' must have vpiNetType = vpiWire (1)";
}

TEST_F(ParameterUnboundedTest, Net_clk_HasLogicTypespec) {
  const auto *net = getNet(m_design, "clk");
  ASSERT_NE(net, nullptr);
  ASSERT_NE(net->getTypespec(), nullptr);
  EXPECT_NE(net->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr) << "'wire clk' must have a LogicTypespec";
}

TEST_F(ParameterUnboundedTest, Net_clk_InitialValueIsZero) {
  // 'wire clk = 0' -- HLC stores the initializer as vpiValue Constant.
  const auto *net = getNet(m_design, "clk");
  ASSERT_NE(net, nullptr);
  const auto *c = net->getValue<hldb::Constant>();
  ASSERT_NE(c, nullptr) << "'wire clk = 0' must have a Constant value";
  EXPECT_EQ(std::string(c->getValue()), "0") << "'wire clk = 0' initial value must be 0";
}

TEST_F(ParameterUnboundedTest, Net_clk_InitialValue_IsInt) {
  const auto *net = getNet(m_design, "clk");
  ASSERT_NE(net, nullptr);
  const auto *c = net->getValue<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiIntConst) << "literal '0' in 'wire clk = 0' must be vpiIntConst";
}

// IEEE 1800-2023 Sec 6.7/6.8: 'clk' has the net-type keyword `wire`, so it
// must not also appear in the module's Variable collection.
TEST_F(ParameterUnboundedTest, Net_clk_IsNotInVariables) {
  const auto *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(m->getVariables() == nullptr || hldb::findByName<hldb::Variable>("clk", m->getVariables()) == nullptr)
      << "'clk' is declared with net-type 'wire'; it must not appear in the module's Variable collection";
}

TEST_F(ParameterUnboundedTest, Net_a_Exists) { EXPECT_NE(getNet(m_design, "a"), nullptr) << "net 'a' not found"; }

TEST_F(ParameterUnboundedTest, Net_a_IsWire) {
  const auto *net = getNet(m_design, "a");
  ASSERT_NE(net, nullptr);
  EXPECT_EQ(net->getNetType(), vpiWire) << "'wire [31:0] a' must have vpiNetType = vpiWire (1)";
}

TEST_F(ParameterUnboundedTest, Net_a_HasLogicTypespec) {
  const auto *net = getNet(m_design, "a");
  ASSERT_NE(net, nullptr);
  ASSERT_NE(net->getTypespec(), nullptr);
  EXPECT_NE(net->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr)
      << "'wire [31:0] a' must have a LogicTypespec";
}

TEST_F(ParameterUnboundedTest, Net_a_Typespec_HasPackedRange) {
  // 'wire [31:0] a' -- the LogicTypespec must have a Range [31:0].
  const auto *net = getNet(m_design, "a");
  ASSERT_NE(net, nullptr);
  ASSERT_NE(net->getTypespec(), nullptr);
  const auto *lts = net->getTypespec()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(lts, nullptr);
  ASSERT_NE(lts->getRanges(), nullptr);
  EXPECT_EQ(lts->getRanges()->size(), 1u) << "'wire [31:0] a' typespec must have exactly one packed range";
}

TEST_F(ParameterUnboundedTest, Net_a_Typespec_Range_LeftIs31) {
  const auto *net = getNet(m_design, "a");
  ASSERT_NE(net, nullptr);
  const auto *lts = net->getTypespec()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(lts, nullptr);
  ASSERT_NE(lts->getRanges(), nullptr);
  const auto *range = (*lts->getRanges())[0];
  ASSERT_NE(range, nullptr);
  const auto *lo = range->getLeftExpr<hldb::Constant>();
  ASSERT_NE(lo, nullptr);
  EXPECT_EQ(std::string(lo->getValue()), "31") << "'wire [31:0] a' left bound must be 31";
}

// IEEE 1800-2023 Sec 6.7/6.8: 'a' has the net-type keyword `wire`, so it must
// not also appear in the module's Variable collection.
TEST_F(ParameterUnboundedTest, Net_a_IsNotInVariables) {
  const auto *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(m->getVariables() == nullptr || hldb::findByName<hldb::Variable>("a", m->getVariables()) == nullptr)
      << "'a' is declared with net-type 'wire'; it must not appear in the module's Variable collection";
}

TEST_F(ParameterUnboundedTest, Net_a_Typespec_Range_RightIsZero) {
  const auto *net = getNet(m_design, "a");
  ASSERT_NE(net, nullptr);
  const auto *lts = net->getTypespec()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(lts, nullptr);
  ASSERT_NE(lts->getRanges(), nullptr);
  const auto *range = (*lts->getRanges())[0];
  ASSERT_NE(range, nullptr);
  const auto *hi = range->getRightExpr<hldb::Constant>();
  ASSERT_NE(hi, nullptr);
  EXPECT_EQ(std::string(hi->getValue()), "0") << "'wire [31:0] a' right bound must be 0";
}

// ===========================================================================
// Always process -- 'always @(posedge clk) a[0:p] = 23'
// ===========================================================================

TEST_F(ParameterUnboundedTest, Process_Collection_HasOneEntry) {
  const auto *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getProcesses(), nullptr);
  EXPECT_EQ(m->getProcesses()->size(), 1u) << "one process (the always block) expected";
}

TEST_F(ParameterUnboundedTest, Process_IsAlways) {
  EXPECT_NE(getAlways(m_design), nullptr) << "process must be an Always node";
}

TEST_F(ParameterUnboundedTest, Always_Type_IsAlways) {
  const auto *al = getAlways(m_design);
  ASSERT_NE(al, nullptr);
  EXPECT_EQ(al->getAlwaysType(), vpiAlways) << "'always' keyword must produce vpiAlwaysType = vpiAlways (1)";
}

TEST_F(ParameterUnboundedTest, Always_Stmt_IsEventControl) {
  EXPECT_NE(getEventControl(m_design), nullptr) << "always stmt must be an EventControl for '@(posedge clk)'";
}

// ===========================================================================
// EventControl -- '@(posedge clk)'
// ===========================================================================

TEST_F(ParameterUnboundedTest, EventControl_Condition_IsPosedge) {
  const auto *ec = getEventControl(m_design);
  ASSERT_NE(ec, nullptr);
  const auto *op = ec->getCondition<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiPosedgeOp) << "'@(posedge clk)' must use vpiPosedgeOp (39)";
}

TEST_F(ParameterUnboundedTest, EventControl_Condition_OperandIsClk) {
  const auto *ec = getEventControl(m_design);
  ASSERT_NE(ec, nullptr);
  const auto *op = ec->getCondition<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  const auto *ref = any_cast<const hldb::RefObj *>((*op->getOperands())[0]);
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), "clk");
}

TEST_F(ParameterUnboundedTest, EventControl_Stmt_IsAssignment) {
  EXPECT_NE(getAssignment(m_design), nullptr) << "EventControl stmt must be an Assignment";
}

// ===========================================================================
// Assignment -- 'a[0:p] = 23' (blocking)
// ===========================================================================

TEST_F(ParameterUnboundedTest, Assignment_IsBlocking) {
  const auto *asgn = getAssignment(m_design);
  ASSERT_NE(asgn, nullptr);
  EXPECT_TRUE(asgn->getBlocking()) << "'a[0:p] = 23' is a blocking assignment (no '<=' operator)";
}

TEST_F(ParameterUnboundedTest, Assignment_Lhs_IsPartSelect) {
  EXPECT_NE(getPartSelect(m_design), nullptr) << "assignment lhs must be a PartSelect for 'a[0:p]'";
}

TEST_F(ParameterUnboundedTest, Assignment_Lhs_NameIsASlice) {
  const auto *ps = getPartSelect(m_design);
  ASSERT_NE(ps, nullptr);
  EXPECT_EQ(ps->getName(), std::string_view("a"));
  EXPECT_EQ(ps->getDecompile(), std::string_view("a[0:p]")) << "PartSelect name must be 'a[0:p]'";
}

// ===========================================================================
// PartSelect -- 'a[0:p]'
// ===========================================================================

TEST_F(ParameterUnboundedTest, PartSelect_Prefix_IsRefObjA) {
  const auto *ps = getPartSelect(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *ref = ps->getPrefix<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "PartSelect prefix must be RefObj('a')";
  EXPECT_EQ(ref->getName(), "a");
}

TEST_F(ParameterUnboundedTest, PartSelect_Prefix_ActualIsNet) {
  const auto *ps = getPartSelect(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *ref = ps->getPrefix<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  EXPECT_NE(ref->getActual<hldb::Net>(), nullptr) << "PartSelect prefix RefObj must resolve to Net 'a'";
}

TEST_F(ParameterUnboundedTest, PartSelect_Range_LeftIsZero) {
  // 'a[0:p]' -- left bound is the constant 0.
  const auto *ps = getPartSelect(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *range = ps->getRange();
  ASSERT_NE(range, nullptr) << "PartSelect must have a Range for '[0:p]'";
  const auto *lo = range->getLeftExpr<hldb::Constant>();
  ASSERT_NE(lo, nullptr);
  EXPECT_EQ(std::string(lo->getValue()), "0") << "'a[0:p]' left bound must be Constant 0";
}

TEST_F(ParameterUnboundedTest, PartSelect_Range_RightIsRefObjP) {
  // 'a[0:p]' -- right bound is the parameter 'p' (a RefObj, not a Constant).
  const auto *ps = getPartSelect(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *range = ps->getRange();
  ASSERT_NE(range, nullptr);
  const auto *ref = range->getRightExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "'a[0:p]' right bound must be RefObj('p'), not a Constant";
  EXPECT_EQ(ref->getName(), "p");
}

TEST_F(ParameterUnboundedTest, PartSelect_Range_RightRefObj_ActualIsParameter) {
  // The RefObj 'p' in the range must resolve to the Parameter node.
  const auto *ps = getPartSelect(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *range = ps->getRange();
  ASSERT_NE(range, nullptr);
  const auto *ref = range->getRightExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  EXPECT_NE(ref->getActual<hldb::Parameter>(), nullptr)
      << "RefObj 'p' in part-select range must resolve to Parameter 'p'";
}

// ===========================================================================
// Assignment RHS -- '23'
// ===========================================================================

TEST_F(ParameterUnboundedTest, Assignment_Rhs_IsConstant23) {
  const auto *asgn = getAssignment(m_design);
  ASSERT_NE(asgn, nullptr);
  const auto *c = asgn->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr) << "assignment rhs must be a Constant";
  EXPECT_EQ(std::string(c->getValue()), "23") << "'a[0:p] = 23' rhs must be Constant 23";
}

TEST_F(ParameterUnboundedTest, Assignment_Rhs_IsInt) {
  const auto *asgn = getAssignment(m_design);
  ASSERT_NE(asgn, nullptr);
  const auto *c = asgn->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiIntConst) << "literal '23' must be vpiIntConst";
}

// ===========================================================================
// Errors the fixture should produce
// ===========================================================================

// Sec 6.20.7: a $-valued parameter may be used only where $ may be written as
// a literal; a part-select bound is not one of those contexts.
TEST_F(ParameterUnboundedTest, DollarParameterAsSelectBoundIsRejected) {
  EXPECT_NE(findEvent(EventType::IllegalUnboundedLiteral, "p", 11, 28), nullptr);
}

// Sec 6.5: "A net cannot be procedurally assigned", which includes a part of
// a net.
TEST_F(ParameterUnboundedTest, ProceduralAssignmentToNetPartSelectIsRejected) {
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, "a", 11, 24), nullptr);
}

// 6.20.2.1: $ as a queue bound, an open range bound, a cycle delay bound and an argument of
// $isunbounded.
static const hldb::Module *getUses(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("unbounded_uses", d->getAllModules());
}

static const hldb::Any *stmtAt(const hldb::Module *m, size_t index) {
  if ((m == nullptr) || (m->getProcesses() == nullptr)) return nullptr;
  for (const hldb::Process *const p : *m->getProcesses()) {
    if (p->getAnyType() != hldb::AnyType::Initial) continue;
    const hldb::Begin *const b = any_cast<hldb::Begin>(any_cast<hldb::Initial>(p)->getStmt());
    if ((b == nullptr) || (b->getStmts() == nullptr) || (b->getStmts()->size() <= index)) return nullptr;
    return b->getStmts()->at(index);
  }
  return nullptr;
}

static bool isUnbounded(const hldb::Any *object) {
  const hldb::Constant *const c = any_cast<hldb::Constant>(object);
  return (c != nullptr) && (c->getConstType() == vpiUnboundedConst);
}

TEST_F(ParameterUnboundedTest, QueueWithUnboundedSizeIsAQueue) {
  const hldb::Module *const m = getUses(m_design);
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const q1 = hldb::findByName<hldb::Variable>("q1", m->getVariables());
  ASSERT_NE(q1, nullptr);
  const hldb::ArrayTypespec *const ts = hldb::getTypespec<hldb::ArrayTypespec>(q1);
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getArrayType(), vpiQueueArray);
}

TEST_F(ParameterUnboundedTest, CycleDelayUpperBoundIsUnbounded) {
  const hldb::Module *const m = getUses(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(m->getConcurrentAssertions()->size(), 1u);
  const hldb::Assert *const a = any_cast<hldb::Assert>(m->getConcurrentAssertions()->at(0));
  ASSERT_NE(a, nullptr);
  const hldb::PropertySpec *const ps = a->getProperty<hldb::PropertySpec>();
  ASSERT_NE(ps, nullptr);
  const hldb::Operation *const delay = ps->getPropertyExpr<hldb::Operation>();
  ASSERT_NE(delay, nullptr);
  ASSERT_NE(delay->getOperands(), nullptr);
  ASSERT_EQ(delay->getOperands()->size(), 4u) << "b1, b2, and the two bounds of ##[1:$]";
  EXPECT_TRUE(isUnbounded(delay->getOperands()->at(3)));
}

TEST_F(ParameterUnboundedTest, OpenRangesAndQueueIndexUseUnbounded) {
  const hldb::IfStmt *const s = any_cast<hldb::IfStmt>(stmtAt(getUses(m_design), 0));
  ASSERT_NE(s, nullptr);
  const hldb::Operation *const in = s->getCondition<hldb::Operation>();
  ASSERT_NE(in, nullptr);
  EXPECT_EQ(in->getOpType(), vpiInsideOp);
  ASSERT_NE(in->getOperands(), nullptr);
  ASSERT_EQ(in->getOperands()->size(), 2u);
  const hldb::Operation *const list = any_cast<hldb::Operation>(in->getOperands()->at(1));
  ASSERT_NE(list, nullptr);
  ASSERT_NE(list->getOperands(), nullptr);
  ASSERT_EQ(list->getOperands()->size(), 2u);
  const hldb::Range *const low = any_cast<hldb::Range>(list->getOperands()->at(0));
  ASSERT_NE(low, nullptr);
  EXPECT_TRUE(isUnbounded(low->getLeftExpr())) << "[$:5]";
  const hldb::Range *const high = any_cast<hldb::Range>(list->getOperands()->at(1));
  ASSERT_NE(high, nullptr);
  EXPECT_TRUE(isUnbounded(high->getRightExpr())) << "[10:$]";

  const hldb::Assignment *const asg = s->getStmt<hldb::Assignment>();
  ASSERT_NE(asg, nullptr);
  const hldb::BitSelect *const last = asg->getRhs<hldb::BitSelect>();
  ASSERT_NE(last, nullptr);
  EXPECT_EQ(last->getName(), std::string_view("q1"));
  EXPECT_TRUE(isUnbounded(last->getIndex())) << "q1[$]";
}

TEST_F(ParameterUnboundedTest, IsUnboundedTakesTheParameter) {
  const hldb::IfStmt *const s = any_cast<hldb::IfStmt>(stmtAt(getUses(m_design), 1));
  ASSERT_NE(s, nullptr);
  const hldb::SysFuncCall *const call = s->getCondition<hldb::SysFuncCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$isunbounded"));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::Any *const actual = hldb::getActual(call->getArguments()->at(0)->getHighConn());
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(actual->getAnyType(), hldb::AnyType::Parameter);
  EXPECT_EQ(actual->getName(), std::string_view("r2"));
}

// 6.20.7: a $ parameter "may be used only where $ may be specified as a literal constant, with the
// exception of queue contexts, where $ parameters are not permitted".
TEST_F(ParameterUnboundedTest, DollarParameterInQueueDimensionIsReported) {
  EXPECT_NE(findEvent(EventType::IllegalUnboundedLiteral, "bad_q", 26, 14), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
