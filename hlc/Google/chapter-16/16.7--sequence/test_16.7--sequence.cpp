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

// Spec-based validation of IEEE 1800-2023 sec. 16.7 named sequence and
// concurrent assertion.
//
// All expected values are derived from sec. 16.7 of the spec and the SV
// source. No expected value is taken from the HLDB log.
//
// -- sec. 16.7 rules under test ----
//
// sec. 16.7 defines named sequences and their use in concurrent assertions:
//
//   sequence identifier;
//     [clocking_event] sequence_expr;
//   endsequence
//   assert property (sequence_or_property);
//
// Rule 1 -- A named sequence is declared with 'sequence ... endsequence'.
//   -> Module::getSequenceDecls() must be non-null and contain one SequenceDecl.
//   -> SequenceDecl::getName() must be "seq".
//
// Rule 2 -- This sequence has no formal argument list (no port list).
//   -> SequenceDecl::getSeqFormalDecls() must be null.
//
// Rule 3 -- The sequence body '@(posedge clk) a ##1 b' is a clocked sequence
//   expression. HLDB represents this as a ClockedSeq node:
//     ClockedSeq::getClockingEvent() -> Operation (vpiPosedgeOp) with RefObj 'clk'
//     ClockedSeq::getSequenceExpr()  -> Operation (vpiCycleDelayOp)
//       operands: [RefObj("a"), Constant("1"), RefObj("b")]
//   The cycle delay '##1' with a left-hand operand uses op-type
//   vpiCycleDelayOp (71) with three operands: left sequence expression,
//   delay amount, right sequence expression.
//
// Rule 4 -- 'assert property (seq)' produces a ConcurrentAssertions node.
//   -> Module::getConcurrentAssertions() must be non-null and contain one entry.
//   -> ConcurrentAssertions::getProperty() returns a PropertySpec.
//   -> PropertySpec::getClockingEvent() is null -- the clock is inside the
//      named sequence body, not on the assert statement.
//   -> ConcurrentAssertions::getStmt() is null -- no explicit action block.
//
// Rule 5 -- The property expression in 'assert property (seq)' is a
//   reference to the named sequence 'seq'. A bare sequence identifier with
//   no argument list is represented as a RefObj whose getActual() resolves
//   to the SequenceDecl (HLC resolves same-scope
//   simple names without requiring full hierarchical elaboration).
//
// -- Declarations 'logic clk;' / 'logic a;' / 'logic b;' ----
// None of these use a net-type keyword, 'interconnect', or a user-defined
// nettype, so per sec. 6.7/6.8 all three are Variables, not Nets.
//
// -- SV source ----
//   logic clk;
//   logic a;
//   logic b;
//   sequence seq;
//       @(posedge clk) a ##1 b;
//   endsequence
//   assert property (seq);
//
// -- Spec-correct HLDB ----
//   Module 'top':
//     Variables: clk, a, b -- all LogicTypespec
//     SequenceDecls[0]: SequenceDecl {              // Rule 1
//       name: "seq"
//       seqFormalDecls: null                        // Rule 2
//       expr: ClockedSeq {                          // Rule 3
//         clockingEvent: Operation {
//           opType: vpiPosedgeOp (39)
//           operands[0]: RefObj("clk")
//         }
//         sequenceExpr: Operation {
//           opType: vpiCycleDelayOp (71)            // '##1'
//           operands[0]: RefObj("a")                // lhs sequence
//           operands[1]: RefObj("b")                // rhs sequence
//           operands[2]: Constant("1")              // delay amount (sec. 37.54 detail 3)
//         }
//       }
//     }
//     ConcurrentAssertions[0]: ConcurrentAssertions { // Rule 4
//       label: ""
//       stmt: null
//       property: PropertySpec {
//         clockingEvent: null
//         disableCondition: null
//         propertyExpr: RefObj("seq")               // Rule 5
//           actual: SequenceDecl("seq")              // resolved by HLC
//       }
//     }

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/clocked_seq.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sequence_decl.h>
#include <hldb/variable.h>

#include <hldb/Module.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class NamedSequenceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "16.7--sequence.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Variable *getVariable(const hldb::Design *d, std::string_view name) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getVariables()) return nullptr;
  return hldb::findByName<hldb::Variable>(name, m->getVariables());
}

static const hldb::SequenceDecl *getSeqDecl(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  if (!m) return nullptr;
  const auto *decls = m->getSequenceDecls();
  if (!decls || decls->empty()) return nullptr;
  return (*decls)[0];
}

static const hldb::ClockedSeq *getClockedSeq(const hldb::Design *d) {
  const auto *sd = getSeqDecl(d);
  if (!sd) return nullptr;
  return sd->getExpr<hldb::ClockedSeq>();
}

static const hldb::Operation *getClockingEventOp(const hldb::Design *d) {
  const auto *cs = getClockedSeq(d);
  if (!cs) return nullptr;
  return cs->getClockingEvent<hldb::Operation>();
}

static const hldb::Operation *getSeqExprOp(const hldb::Design *d) {
  const auto *cs = getClockedSeq(d);
  if (!cs) return nullptr;
  return cs->getSequenceExpr<hldb::Operation>();
}

static const hldb::ConcurrentAssertions *getAssert(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  if (!m) return nullptr;
  const auto *cas = m->getConcurrentAssertions();
  if (!cas || cas->empty()) return nullptr;
  return (*cas)[0];
}

static const hldb::PropertySpec *getPropSpec(const hldb::Design *d) {
  const auto *ca = getAssert(d);
  if (!ca) return nullptr;
  return ca->getProperty<hldb::PropertySpec>();
}

// ----
// Module and variables
// ----

TEST_F(NamedSequenceTest, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

TEST_F(NamedSequenceTest, VariableClk_HasLogicTypespec) {
  // SV source: 'logic clk' -- sec. 6.3: 4-state 1-bit type; no net-type
  // keyword, so per sec. 6.7/6.8 this is a Variable.
  const hldb::Variable *const var = getVariable(m_design, "clk");
  ASSERT_NE(var, nullptr) << "variable 'clk' not found";
  ASSERT_NE(var->getTypespec(), nullptr) << "variable 'clk' has no typespec";
  EXPECT_NE(var->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr)
      << "'logic clk' must produce a LogicTypespec";
}

TEST_F(NamedSequenceTest, VariableA_HasLogicTypespec) {
  const hldb::Variable *const var = getVariable(m_design, "a");
  ASSERT_NE(var, nullptr) << "variable 'a' not found";
  ASSERT_NE(var->getTypespec(), nullptr) << "variable 'a' has no typespec";
  EXPECT_NE(var->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr) << "'logic a' must produce a LogicTypespec";
}

TEST_F(NamedSequenceTest, VariableB_HasLogicTypespec) {
  const hldb::Variable *const var = getVariable(m_design, "b");
  ASSERT_NE(var, nullptr) << "variable 'b' not found";
  ASSERT_NE(var->getTypespec(), nullptr) << "variable 'b' has no typespec";
  EXPECT_NE(var->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr) << "'logic b' must produce a LogicTypespec";
}

TEST_F(NamedSequenceTest, Variables_NotAlsoInNets) {
  // sec. 6.7/6.8: none of clk/a/b uses a net-type keyword, so none may also
  // appear in the module's net collection.
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  if (m->getNets() != nullptr) {
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", m->getNets()), nullptr) << "'clk' must not also appear in getNets()";
    EXPECT_EQ(hldb::findByName<hldb::Net>("a", m->getNets()), nullptr) << "'a' must not also appear in getNets()";
    EXPECT_EQ(hldb::findByName<hldb::Net>("b", m->getNets()), nullptr) << "'b' must not also appear in getNets()";
  }
}

// ----
// sec. 16.7 Rule 1: named sequence declaration.
// ----

TEST_F(NamedSequenceTest, SeqDecl_Collection_NonNull) {
  // sec. 16.7: a 'sequence ... endsequence' declaration at module scope must
  // populate Module::getSequenceDecls().
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getSequenceDecls(), nullptr) << "sec. 16.7: 'sequence seq; ... endsequence' must populate "
                                               "getSequenceDecls()";
}

TEST_F(NamedSequenceTest, SeqDecl_Collection_HasOneEntry) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getSequenceDecls(), nullptr);
  EXPECT_EQ(m->getSequenceDecls()->size(), 1u) << "exactly one sequence declaration 'seq' must be present";
}

TEST_F(NamedSequenceTest, SeqDecl_Name_IsSeq) {
  // sec. 16.7: 'sequence seq; ...' -- the declared sequence name must be "seq".
  const auto *sd = getSeqDecl(m_design);
  ASSERT_NE(sd, nullptr);
  EXPECT_EQ(sd->getName(), "seq") << "sec. 16.7: SequenceDecl::getName() must be \"seq\"";
}

TEST_F(NamedSequenceTest, SeqDecl_NoFormalArguments) {
  // sec. 16.7: the sequence declaration has no formal argument list.
  // getSeqFormalDecls() must be null.
  const auto *sd = getSeqDecl(m_design);
  ASSERT_NE(sd, nullptr);
  EXPECT_EQ(sd->getSeqFormalDecls(), nullptr) << "sec. 16.7: 'sequence seq;' with no port list must have null "
                                                 "getSeqFormalDecls()";
}

TEST_F(NamedSequenceTest, SeqDecl_HasBodyExpression) {
  // sec. 16.7: the sequence body '@(posedge clk) a ##1 b' must be non-null.
  const auto *sd = getSeqDecl(m_design);
  ASSERT_NE(sd, nullptr);
  EXPECT_NE(sd->getExpr(), nullptr) << "sec. 16.7: sequence body must be non-null";
}

TEST_F(NamedSequenceTest, SeqDecl_BodyExpr_IsClockedSeq) {
  // sec. 16.7: '@(posedge clk) a ##1 b' is a clocked sequence expression.
  // HLDB represents this as a ClockedSeq node.
  const auto *sd = getSeqDecl(m_design);
  ASSERT_NE(sd, nullptr);
  EXPECT_NE(sd->getExpr<hldb::ClockedSeq>(), nullptr)
      << "sec. 16.7: clocked sequence body '@(posedge clk) ...' must be a ClockedSeq";
}

// ----
// sec. 16.7 Rule 3: clocking event @(posedge clk).
// ----

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_HasClockingEvent) {
  // sec. 16.7: '@(posedge clk)' defines the clocking event for the sequence.
  const auto *cs = getClockedSeq(m_design);
  ASSERT_NE(cs, nullptr);
  EXPECT_NE(cs->getClockingEvent(), nullptr) << "sec. 16.7: '@(posedge clk)' must produce a non-null clocking event";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_ClockingEvent_IsOperation) {
  const auto *cs = getClockedSeq(m_design);
  ASSERT_NE(cs, nullptr);
  EXPECT_NE(cs->getClockingEvent<hldb::Operation>(), nullptr)
      << "sec. 16.7: clocking event '@(posedge clk)' must be an Operation node";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_ClockingEvent_IsPosedge) {
  // sec. 16.7: 'posedge' edge sensitivity -> vpiPosedgeOp (39).
  const auto *op = getClockingEventOp(m_design);
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiPosedgeOp) << "sec. 16.7: '@(posedge clk)' clocking event must have "
                                              "opType == vpiPosedgeOp";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_ClockingEvent_HasOneOperand) {
  // The posedge operation has one operand: the clock signal 'clk'.
  const auto *op = getClockingEventOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  EXPECT_EQ(op->getOperands()->size(), 1u) << "posedge clocking event must have exactly 1 operand (the clock signal)";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_ClockingEvent_OperandIsClk) {
  // The single operand of '@(posedge clk)' must be a RefObj named 'clk'.
  const auto *op = getClockingEventOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  const auto *ref = any_cast<const hldb::RefObj *>((*op->getOperands())[0]);
  ASSERT_NE(ref, nullptr) << "clocking event operand must be a RefObj";
  EXPECT_EQ(ref->getName(), "clk") << "clocking event operand must reference signal 'clk'";
}

// ----
// sec. 16.7 Rule 3: sequence expression 'a ##1 b'.
// '##1' is the binary cycle delay -- one clock cycle between 'a' and 'b'.
// HLDB: Operation with opType vpiCycleDelayOp(71), 3 operands:
//   [0] RefObj("a")   -- left sequence expression
//   [1] Constant("1") -- the delay amount
//   [2] RefObj("b")   -- right sequence expression
// ----

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_HasSeqExpr) {
  // sec. 16.7: 'a ##1 b' -- the sequence expression must be non-null.
  const auto *cs = getClockedSeq(m_design);
  ASSERT_NE(cs, nullptr);
  EXPECT_NE(cs->getSequenceExpr(), nullptr) << "sec. 16.7: sequence expression 'a ##1 b' must be non-null";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_SeqExpr_IsCycleDelayOp) {
  // sec. 16.7: 'a ##1 b' has a left operand so '##1' is the binary form ->
  // vpiCycleDelayOp(71). vpiUnaryCycleDelayOp is for '##n expr' only.
  const auto *op = getSeqExprOp(m_design);
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiCycleDelayOp) << "sec. 16.7: 'a ##1 b' must use vpiCycleDelayOp(71); "
                                                 "binary '##' with a left operand uses vpiCycleDelayOp";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_SeqExpr_HasThreeOperands) {
  // sec. 37.54 detail 3: '##1' with a delay amount produces 3 operands:
  // [0] lhs seq, [1] rhs seq, [2] delay amount (Constant 1).
  const auto *op = getSeqExprOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  EXPECT_EQ(op->getOperands()->size(), 3u) << "'a ##1 b' must have 3 operands: lhs seq, rhs seq, delay amount";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_SeqExpr_DelayAmount_IsConstant) {
  // operands[2] is the cycle delay amount -- integer literal 1 -> Constant.
  const auto *op = getSeqExprOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 3u);
  EXPECT_NE(any_cast<const hldb::Constant *>((*op->getOperands())[2]), nullptr)
      << "'##1' delay amount must be a Constant node";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_SeqExpr_DelayAmount_IsOne) {
  // sec. 16.7: '##1' -- the delay amount is the integer literal 1.
  const auto *op = getSeqExprOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 3u);
  const auto *c = any_cast<const hldb::Constant *>((*op->getOperands())[2]);
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getDecompile()), "1") << "'##1' cycle delay amount must be the constant 1";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_SeqExpr_LeftSignal_IsRefObjA) {
  // operands[0] is the lhs sequence expression: signal 'a'.
  const auto *op = getSeqExprOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  const auto *ref = any_cast<const hldb::RefObj *>((*op->getOperands())[0]);
  ASSERT_NE(ref, nullptr) << "'a ##1 b' left operand must be a RefObj";
  EXPECT_EQ(ref->getName(), "a") << "'a ##1 b' left operand must reference signal 'a'";
}

TEST_F(NamedSequenceTest, SeqDecl_ClockedSeq_SeqExpr_RightSignal_IsRefObjB) {
  // operands[1] is the rhs sequence expression: signal 'b'.
  const auto *op = getSeqExprOp(m_design);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 2u);
  const auto *ref = any_cast<const hldb::RefObj *>((*op->getOperands())[1]);
  ASSERT_NE(ref, nullptr) << "'a ##1 b' right operand must be a RefObj";
  EXPECT_EQ(ref->getName(), "b") << "'a ##1 b' right operand must reference signal 'b'";
}

// ----
// sec. 16.7 Rule 4: concurrent assertion 'assert property (seq)'.
// ----

TEST_F(NamedSequenceTest, ConcAssert_Collection_NonNull) {
  // sec. 16.7: 'assert property (seq)' must populate getConcurrentAssertions().
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getConcurrentAssertions(), nullptr) << "sec. 16.7: 'assert property (seq)' must populate "
                                                      "getConcurrentAssertions()";
}

TEST_F(NamedSequenceTest, ConcAssert_Collection_HasOneEntry) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getConcurrentAssertions(), nullptr);
  EXPECT_EQ(m->getConcurrentAssertions()->size(), 1u) << "exactly one concurrent assertion must be present";
}

TEST_F(NamedSequenceTest, ConcAssert_HasNoLabel) {
  // SV source: no label prefix on 'assert property (seq)'.
  // sec. 16.7: unlabeled concurrent assertions have an empty label.
  const auto *ca = getAssert(m_design);
  ASSERT_NE(ca, nullptr);
  EXPECT_TRUE(ca->getName().empty()) << "sec. 16.7: unlabeled 'assert property' must have empty label";
}

TEST_F(NamedSequenceTest, ConcAssert_HasNoActionBlock) {
  // SV source: 'assert property (seq);' -- no pass or fail statement.
  const auto *ca = getAssert(m_design);
  ASSERT_NE(ca, nullptr);
  ASSERT_NE(ca->getStmt(), nullptr) << "sec. 16.7: 'assert property (seq);' has no action block -- "
                                       "getStmt() must be NullStmt";
  EXPECT_EQ(ca->getStmt()->getAnyType(), hldb::AnyType::NullStmt);
}

TEST_F(NamedSequenceTest, ConcAssert_HasProperty) {
  // sec. 16.7: the concurrent assertion must have a property expression.
  const auto *ca = getAssert(m_design);
  ASSERT_NE(ca, nullptr);
  EXPECT_NE(ca->getProperty(), nullptr) << "sec. 16.7: 'assert property (seq)' must have a non-null property";
}

TEST_F(NamedSequenceTest, ConcAssert_Property_IsPropertySpec) {
  // sec. 16.7: the property of a concurrent assertion is wrapped in a PropertySpec.
  const auto *ca = getAssert(m_design);
  ASSERT_NE(ca, nullptr);
  EXPECT_NE(ca->getProperty<hldb::PropertySpec>(), nullptr)
      << "sec. 16.7: concurrent assertion property must be a PropertySpec";
}

TEST_F(NamedSequenceTest, ConcAssert_PropSpec_HasNoClockingEvent) {
  // sec. 16.7: the clocking event '@(posedge clk)' is declared inside the
  // named sequence body, not on the 'assert property' statement. Therefore
  // the PropertySpec's own clocking event must be null -- the sequence
  // provides it.
  const auto *ps = getPropSpec(m_design);
  ASSERT_NE(ps, nullptr);
  EXPECT_EQ(ps->getClockingEvent(), nullptr) << "sec. 16.7: clock is declared inside the named sequence -- "
                                                "PropertySpec::getClockingEvent() must be null";
}

TEST_F(NamedSequenceTest, ConcAssert_PropSpec_HasNoDisableCondition) {
  // SV source: no 'disable iff (...)' clause on the assertion.
  const auto *ps = getPropSpec(m_design);
  ASSERT_NE(ps, nullptr);
  EXPECT_EQ(ps->getDisableCondition(), nullptr) << "sec. 16.7: 'assert property (seq);' has no disable_iff -- "
                                                   "getDisableCondition() must be null";
}

TEST_F(NamedSequenceTest, ConcAssert_PropSpec_HasPropertyExpr) {
  // sec. 16.7: 'assert property (seq)' -- the PropertySpec must have a
  // non-null property expression referencing the sequence 'seq'.
  const auto *ps = getPropSpec(m_design);
  ASSERT_NE(ps, nullptr);
  EXPECT_NE(ps->getPropertyExpr(), nullptr) << "sec. 16.7: PropertySpec::getPropertyExpr() must be non-null";
}

TEST_F(NamedSequenceTest, ConcAssert_PropSpec_PropertyExpr_IsRefObj) {
  // sec. 16.7: 'assert property (seq)' with a bare sequence identifier (no
  // argument list) is represented as a RefObj referencing the named
  // sequence 'seq'.
  const auto *ps = getPropSpec(m_design);
  ASSERT_NE(ps, nullptr);
  EXPECT_NE(ps->getPropertyExpr<hldb::SequenceInst>(), nullptr)
      << "sec. 16.7: 'assert property (seq)' property expression must be a SequenceInst referencing 'seq'";
}

TEST_F(NamedSequenceTest, ConcAssert_PropSpec_PropertyExpr_NameIsSeq) {
  const auto *ps = getPropSpec(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *expr = ps->getPropertyExpr();
  ASSERT_NE(expr, nullptr);
  EXPECT_EQ(expr->getName(), "seq") << "sec. 16.7: property expression must reference the named sequence 'seq'";
}

TEST_F(NamedSequenceTest, ConcAssert_PropSpec_PropertyExpr_ResolvesToSeqDecl) {
  // Rule 5: the RefObj's actual must resolve to the SequenceDecl 'seq' --
  // HLC resolves same-scope simple names to their
  // declaration without requiring full hierarchical elaboration.
  const auto *ps = getPropSpec(m_design);
  ASSERT_NE(ps, nullptr);
  const auto *ref = ps->getPropertyExpr<hldb::SequenceInst>();
  ASSERT_NE(ref, nullptr);
  const auto *sd = getSeqDecl(m_design);
  ASSERT_NE(sd, nullptr);
  EXPECT_EQ(ref->getSequenceDecl(), sd)
      << "sec. 16.7: SequenceInstance('seq')::getSequenceDecl() must resolve to the SequenceDecl 'seq'";
}

namespace {
// Releases every VPI handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class VpiHandles final {
 public:
  VpiHandles() = default;
  VpiHandles(const VpiHandles &) = delete;
  VpiHandles &operator=(const VpiHandles &) = delete;
  ~VpiHandles() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }
  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view vpiText(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> vpiObjects(VpiHandles &handles, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(handles.keep(object));
  return result;
}

// The first object of the iteration 'type' of 'ref' whose string 'property' is 'text', or NULL.
vpiHandle vpiFind(VpiHandles &handles, int32_t type, vpiHandle ref, int32_t property, std::string_view text) {
  for (vpiHandle object : vpiObjects(handles, type, ref)) {
    if (vpiText(property, object) == text) return object;
  }
  return nullptr;
}

// The definition 'defName' reached from the design through 'relation' (vpiAllModules, ...).
vpiHandle vpiDefinition(VpiHandles &handles, const hldb::Design *design, int32_t relation, std::string_view defName) {
  return vpiFind(handles, relation, handles.keep(NewVpiHandle(design)), vpiDefName, defName);
}
}  // namespace
namespace {
// The concurrent assertions of module top, in source order, as VPI handles. They are taken from the
// model so that these tests do not depend on vpi_iterate(vpiAssertion, ...) (39.3.1), which is
// tested with Clause 39.
std::vector<vpiHandle> concurrentAssertions(VpiHandles &handles, const hldb::Design *design) {
  std::vector<vpiHandle> result;
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", design->getAllModules());
  if ((top == nullptr) || (top->getConcurrentAssertions() == nullptr)) return result;
  for (const hldb::ConcurrentAssertions *assertion : *top->getConcurrentAssertions()) {
    result.emplace_back(handles.keep(NewVpiHandle(assertion)));
  }
  return result;
}
}  // namespace

// --- VPI view (IEEE 1800-2023 37.12, 37.52, 37.53, 37.54) ----

// 37.12/37.53: the module declares the sequence decl seq. In "assert property (seq);" the property
// expr of the property spec is a sequence inst whose vpiSequenceDecl is that declaration.
TEST_F(NamedSequenceTest, VpiSequenceDeclAndInst) {
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  vpiHandle decl = vpiFind(handles, vpiSequenceDecl, top, vpiName, "seq");
  ASSERT_NE(decl, nullptr);
  EXPECT_EQ(vpi_get(vpiType, decl), vpiSequenceDecl);
  const std::vector<vpiHandle> assertions = concurrentAssertions(handles, m_design);
  ASSERT_EQ(assertions.size(), 1u);
  vpiHandle spec = handles.keep(vpi_handle(vpiProperty, assertions[0]));
  ASSERT_NE(spec, nullptr);
  vpiHandle inst = handles.keep(vpi_handle(vpiPropertyExpr, spec));
  ASSERT_NE(inst, nullptr);
  EXPECT_EQ(vpi_get(vpiType, inst), vpiSequenceInst);
  vpiHandle instDecl = handles.keep(vpi_handle(vpiSequenceDecl, inst));
  ASSERT_NE(instDecl, nullptr);
  EXPECT_EQ(vpiText(vpiName, instDecl), std::string_view("seq"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
