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

// Spec-based validation of IEEE 1800-2023 ss.6.20.5 specparam scope rule
// (invalid use of specparam name in a parameter constant_expression).
// SV: tests/Google/chapter-6/6.20.5--specparam_inv.sv
//
//   module top();
//       specparam delay = 50;
//       parameter p = delay + 2;   // INVALID -- see below
//   endmodule
//
//   module top_range();
//       specparam w = 4;
//       logic [w:0] v;             // INVALID -- a specparam in a declaration range
//   endmodule
//
// -- ss.6.20.5 rules under test -----------------------------------------------
//
// Specparam scope restriction (ss.6.20.5):
//   * A specparam "can appear in any expression that is not assigned to a
//     parameter and is not part of the range specification of a declaration",
//     and is permitted both within a specify block and in the module body.
//   * "parameter and localparam shall not be assigned a constant expression
//     that includes any specify parameters": 'parameter p = delay + 2'
//     violates this rule.
//   * The compiler must reject this construct. HLC reports
//     IllegalSpecparamUse naming the specparam 'delay' at its
//     use, 19:16.
//   * 'logic [w:0] v' uses the specparam 'w' in the range specification of a
//     declaration, which the same sentence excludes: IllegalSpecparamUse
//     naming 'w' at 24:9.
//
// Error-recovery representation (structural reference, not spec-mandated):
//   * HLC still produces a partial HLDB despite the error:
//       - 'delay' lives in getSpecParams() as a SpecParam (correctly isolated).
//       - 'p' lives in getParameters() as a Parameter (parsed despite the error).
//       - The default (vpiExpr) of 'p' is an add Operation whose left operand
//         is a RefObj named "delay" and whose right operand is Constant "2".
//   * The reference names the specparam 'delay' declared just before it and
//     is bound to that SpecParam (the use is illegal, the name is not
//     unknown).
//
// -- HLDB tree ----------------------------------------------------------------
//
//   Module name:top  [ERROR: IllegalSpecparamUse on line 19]
//   +-- getParameters() (AnyCollection, 1 item)
//   |   +-- [0] Parameter name:"p"  localParam: false
//   |           typespec: RefTypespec -> LogicTypespec  (implicit, no keyword)
//   |           expr: Operation { opType: vpiAddOp (24) }
//   |               operands[0]: RefObj name:"delay"  (actual: SpecParam "delay")
//   |               operands[1]: Constant { vpiDecompile: "2" }
//   +-- getSpecParams() (SpecParamCollection, 1 item)
//       +-- [0] SpecParam name:"delay"
//               getExprs()[0]: Constant { vpiDecompile: "50" }
//
// -- VPI constants ------------------------------------------------------------
//   vpiAddOp = 24  (binary addition, vpi_user.h)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/spec_param.h>
#include <hldb/vpi_user.h>

#include <string>

namespace hlc {

class SpecparamInvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.20.5--specparam_inv.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::SpecParam *getSpecParam(const hldb::Design *d, std::string_view name) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getSpecParams()) return nullptr;
  return hldb::findByName<hldb::SpecParam>(name, m->getSpecParams());
}

static const hldb::Parameter *getParameter(const hldb::Design *d, std::string_view name) {
  const hldb::Module *m = getTop(d);
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, m->getParameters());
}

// ===========================================================================
// Module
// ===========================================================================

TEST_F(SpecparamInvTest, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

// ===========================================================================
// specparam delay = 50  (valid on its own)
// ===========================================================================

// ss.6.20.5: 'specparam delay' is syntactically valid; the specparam
// collection must exist.
TEST_F(SpecparamInvTest, SpecParamCollectionExists) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getSpecParams(), nullptr) << "ss.6.20.5: 'specparam delay' must produce a non-null specparam collection";
}

// ss.6.20.5: exactly one specparam is declared.
TEST_F(SpecparamInvTest, SpecParamCount) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getSpecParams(), nullptr);
  EXPECT_EQ(m->getSpecParams()->size(), 1u) << "module 'top' declares exactly one specparam: delay";
}

// ss.6.20.5: the specparam 'delay' must appear in getSpecParams().
TEST_F(SpecparamInvTest, Delay_Exists) {
  EXPECT_NE(getSpecParam(m_design, "delay"), nullptr) << "ss.6.20.5: 'specparam delay' must appear in getSpecParams()";
}

// ===========================================================================
// parameter p = delay + 2  (invalid -- specparam used in param expression)
// ===========================================================================

// IEEE 1800-2023 6.20.5: "parameter and localparam shall not be assigned a
// constant expression that includes any specify parameters." Line 19 assigns
// 'delay + 2' to parameter p; the error names the specparam 'delay' at 19:16.
TEST_F(SpecparamInvTest, SpecparamInParameterExpressionIsReported) {
  ASSERT_NE(findEvent(EventType::IllegalSpecparamUse, "delay", 19, 16), nullptr)
      << "6.20.5: specparam 'delay' must not appear in the value of parameter 'p'";
}

// IEEE 1800-2023 6.20.5: a specparam "can appear in any expression that is not
// assigned to a parameter and is not part of the range specification of a
// declaration". Line 24 uses 'w' in the range of 'logic [w:0] v'.
TEST_F(SpecparamInvTest, SpecparamInDeclarationRangeIsReported) {
  ASSERT_NE(findEvent(EventType::IllegalSpecparamUse, "w", 24, 9), nullptr)
      << "6.20.5: specparam 'w' must not appear in the range of the declaration of 'v'";
}

// The parameter 'p' is syntactically parsed and appears in getParameters()
// despite the error on its RHS expression.
TEST_F(SpecparamInvTest, ParameterCollectionExists) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getParameters(), nullptr) << "module 'top' must have a parameter collection (parameter p is declared)";
}

// Exactly one parameter 'p' is declared.
TEST_F(SpecparamInvTest, ParameterCount) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getParameters(), nullptr);
  EXPECT_EQ(m->getParameters()->size(), 1u) << "module 'top' declares exactly one parameter: p";
}

TEST_F(SpecparamInvTest, P_Exists) { EXPECT_NE(getParameter(m_design, "p"), nullptr) << "'p' not found in parameters"; }

// 'parameter' (without localparam) must not be marked as a localparam.
TEST_F(SpecparamInvTest, P_IsNotLocalParam) {
  const hldb::Parameter *p = getParameter(m_design, "p");
  ASSERT_NE(p, nullptr);
  EXPECT_FALSE(p->getLocalParam()) << "ss.6.20.2: 'parameter p' must NOT be marked as a localparam";
}

// The RHS of 'p' is the compound expression 'delay + 2'; it must be an
// Operation node (not a plain Constant).
TEST_F(SpecparamInvTest, P_ExprIsOperation) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  EXPECT_NE(pa->getExpr<hldb::Operation>(), nullptr) << "'delay + 2' must be represented as an Operation node";
}

// The '+' operator must have opType vpiAddOp (24).
TEST_F(SpecparamInvTest, P_Expr_IsAddOperation) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  const hldb::Operation *op = pa->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiAddOp) << "'+' must have opType vpiAddOp (24)";
}

// The add operation has exactly two operands: the 'delay' reference and '2'.
TEST_F(SpecparamInvTest, P_Rhs_HasTwoOperands) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  const hldb::Operation *op = pa->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  EXPECT_EQ(op->getOperands()->size(), 2u) << "'delay + 2' must have exactly two operands";
}

// The left operand is the reference to 'delay'.
TEST_F(SpecparamInvTest, P_Expr_LeftOperand_IsRefObjDelay) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  const hldb::Operation *op = pa->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>((*op->getOperands())[0]);
  ASSERT_NE(ref, nullptr) << "'delay' in 'delay + 2' must be a RefObj";
  EXPECT_EQ(ref->getName(), std::string_view("delay"));
}

// ss.6.20.5: the name 'delay' refers to the specparam declared on the line
// before; the use is illegal in a parameter value, but the reference still
// denotes that specparam.
TEST_F(SpecparamInvTest, P_Expr_LeftOperand_BindsToSpecParam) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  const hldb::Operation *op = pa->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>((*op->getOperands())[0]);
  ASSERT_NE(ref, nullptr);
  ASSERT_NE(ref->getActual(), nullptr);
  EXPECT_EQ(ref->getActual(), getSpecParam(m_design, "delay"));
}

// The right operand '2' must be a Constant.
TEST_F(SpecparamInvTest, P_Expr_RightOperand_IsConstant) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  const hldb::Operation *op = pa->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 2u);
  EXPECT_NE(any_cast<hldb::Constant>((*op->getOperands())[1]), nullptr) << "'2' in 'delay + 2' must be a Constant node";
}

// The right operand must decompile to "2".
TEST_F(SpecparamInvTest, P_Expr_RightOperand_Is2) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr);
  const hldb::Operation *op = pa->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 2u);
  const hldb::Constant *c = any_cast<hldb::Constant>((*op->getOperands())[1]);
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getDecompile()), "2") << "'2' in 'delay + 2' must decompile to \"2\"";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
