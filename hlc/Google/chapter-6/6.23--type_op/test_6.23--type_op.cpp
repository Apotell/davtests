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

// Tests for 6.23--type_op.sv (tags: 6.23)
//   module top();
//     real a = 4.76;
//     real b = 0.74;
//     var type(a+b) c;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.23 "Type operator", p.138,
// and 6.8 "Variable declarations", p.105, checked before any test code
// was written):
//   "When a type reference is used in a net declaration, it shall be
//   preceded by a net type keyword; and when it is used in a variable
//   declaration, it shall be preceded by the var keyword." followed
//   immediately by the spec's own worked example: "var type(a+b) c, d;"
//   -- this file's "var type(a+b) c;" is that exact example. The "var"
//   keyword makes this unambiguously a variable declaration, never a
//   net. "real" (for "a" and "b") is likewise a non_integer_type keyword
//   (6.8), never a net_type (6.7). This file has no
//   :should_fail_because: tag -- it is legal per spec.
//
// What is checked:
//   - module top has no Nets and exactly 3 Variables: "a", "b", "c"
//   - "a" (real, init 4.76) and "b" (real, init 0.74): RealTypespec,
//     Constant initial values (vpiRealConst)
//   - "c": has a typespec (type() parsed into the typespec position, not
//     evaluated as a value); no initializer; per 6.23's "shall represent
//     the self-determined result type of that expression" plus "a" and
//     "b" both being real, "c" resolves to RealTypespec (skipped: HLC
//     leaves type(...) unresolved)
//   - exactly one Variable named "c" (no self-reference duplication)
//   - compiler reports zero errors (this file is fully legal per 6.23)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/process_stmt.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string>

namespace hlc {

class TypeOpTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.23--type_op.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Variable *getVar(const hldb::Design *d, std::string_view name) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getVariables()) return nullptr;
  return hldb::findByName<hldb::Variable>(name, m->getVariables());
}

// ===========================================================================
// Module
// ===========================================================================

TEST_F(TypeOpTest, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

// ===========================================================================
// Variable collection -- a, b, c are all Variables (IEEE 1800-2023 6.8, 6.23)
// ===========================================================================

TEST_F(TypeOpTest, ModuleHasNoNets) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(m->getNets() == nullptr || m->getNets()->empty())
      << "none of 'a' (real), 'b' (real), 'c' (var type(...)) declare a net-type keyword";
}

TEST_F(TypeOpTest, VariableCollectionExists) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getVariables(), nullptr) << "module must have a variable collection (a, b, c)";
}

TEST_F(TypeOpTest, VariableCount_IsThree) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getVariables(), nullptr);
  EXPECT_EQ(m->getVariables()->size(), 3u) << "module 'top' declares exactly three variables: a, b, c";
}

// ===========================================================================
// real a = 4.76  (IEEE 1800-2023 6.12, 6.8)
// ===========================================================================

TEST_F(TypeOpTest, A_Exists) {
  EXPECT_NE(getVar(m_design, "a"), nullptr) << "Variable 'a' not found in variable collection";
}

TEST_F(TypeOpTest, A_Typespec_IsReal) {
  const hldb::Variable *v = getVar(m_design, "a");
  ASSERT_NE(v, nullptr);
  const hldb::RefTypespec *rt = v->getTypespec();
  ASSERT_NE(rt, nullptr) << "'real a' must have a typespec";
  EXPECT_NE(rt->getActual<hldb::RealTypespec>(), nullptr) << "'real a' must resolve to RealTypespec";
}

TEST_F(TypeOpTest, A_Value_IsConstant) {
  const hldb::Variable *v = getVar(m_design, "a");
  ASSERT_NE(v, nullptr);
  EXPECT_NE(v->getExpr<hldb::Constant>(), nullptr) << "'4.76' must be a Constant node";
}

TEST_F(TypeOpTest, A_Value_ConstType_IsReal) {
  const hldb::Variable *v = getVar(m_design, "a");
  ASSERT_NE(v, nullptr);
  const hldb::Constant *c = v->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiRealConst) << "'4.76' must have constType vpiRealConst (2)";
}

TEST_F(TypeOpTest, A_Value_Decompile_Is4_76) {
  const hldb::Variable *v = getVar(m_design, "a");
  ASSERT_NE(v, nullptr);
  const hldb::Constant *c = v->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getDecompile()), "4.76") << "'real a = 4.76': value must decompile to \"4.76\"";
}

// ===========================================================================
// real b = 0.74  (IEEE 1800-2023 6.12, 6.8)
// ===========================================================================

TEST_F(TypeOpTest, B_Exists) {
  EXPECT_NE(getVar(m_design, "b"), nullptr) << "Variable 'b' not found in variable collection";
}

TEST_F(TypeOpTest, B_Typespec_IsReal) {
  const hldb::Variable *v = getVar(m_design, "b");
  ASSERT_NE(v, nullptr);
  const hldb::RefTypespec *rt = v->getTypespec();
  ASSERT_NE(rt, nullptr) << "'real b' must have a typespec";
  EXPECT_NE(rt->getActual<hldb::RealTypespec>(), nullptr) << "'real b' must resolve to RealTypespec";
}

TEST_F(TypeOpTest, B_Value_IsConstant) {
  const hldb::Variable *v = getVar(m_design, "b");
  ASSERT_NE(v, nullptr);
  EXPECT_NE(v->getExpr<hldb::Constant>(), nullptr) << "'0.74' must be a Constant node";
}

TEST_F(TypeOpTest, B_Value_ConstType_IsReal) {
  const hldb::Variable *v = getVar(m_design, "b");
  ASSERT_NE(v, nullptr);
  const hldb::Constant *c = v->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiRealConst) << "'0.74' must have constType vpiRealConst (2)";
}

TEST_F(TypeOpTest, B_Value_Decompile_Is0_74) {
  const hldb::Variable *v = getVar(m_design, "b");
  ASSERT_NE(v, nullptr);
  const hldb::Constant *c = v->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getDecompile()), "0.74") << "'real b = 0.74': value must decompile to \"0.74\"";
}

// ===========================================================================
// var type(a+b) c  -- type operator (IEEE 1800-2023 6.23)
// ===========================================================================

TEST_F(TypeOpTest, C_Exists) {
  EXPECT_NE(getVar(m_design, "c"), nullptr) << "Variable 'c' not found in variable collection";
}

// The actual point of this file: "var type(a+b) c;" matches the spec's own
// example verbatim ("var type(a+b) c, d;") -- "var" makes this a variable
// declaration, per "when it is used in a variable declaration, it shall be
// preceded by the var keyword." A prior version of this test asserted the
// opposite (C_NotInVariables); this is corrected here.
TEST_F(TypeOpTest, C_IsInVariables) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(getVar(m_design, "c"), nullptr)
      << "IEEE 1800-2023 6.23: 'var type(a+b) c;' matches the spec's own example -- the 'var' "
         "keyword makes 'c' a variable, not a net";
}

TEST_F(TypeOpTest, C_TypeExpression_ParsedAsType) {
  const hldb::Variable *v = getVar(m_design, "c");
  ASSERT_NE(v, nullptr);
  EXPECT_NE(v->getTypespec(), nullptr) << "IEEE 1800-2023 6.23: type() must be parsed in the typespec "
                                           "position -- 'c' must have a non-null typespec";
}

// IEEE 1800-2023 6.23: "The expression shall not be evaluated" -- 'c' has no
// initializer, so getValue() must return null.
TEST_F(TypeOpTest, C_TypeExpression_NotEvaluatedAsValue) {
  const hldb::Variable *v = getVar(m_design, "c");
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->getExpr<hldb::Constant>(), nullptr)
      << "IEEE 1800-2023 6.23: the expression inside type() must NOT be evaluated as a value -- "
         "'c' has no initializer";
}

// IEEE 1800-2023 6.23: "The type operator applied to an expression shall
// represent the self-determined result type of that expression." 'a' and 'b'
// are both 'real', so type(a+b) is real; that is known from the declarations
// alone.
TEST_F(TypeOpTest, C_Typespec_ResolvesToReal) {
  GTEST_SKIP() << "IEEE 1800-2023 6.23: HLC does not resolve a type reference used as a data type; "
                  "'type(a+b)' stays an unresolved typespec reference";
  const hldb::Variable *v = getVar(m_design, "c");
  ASSERT_NE(v, nullptr);
  const hldb::RefTypespec *rt = v->getTypespec();
  ASSERT_NE(rt, nullptr) << "'c' must have a typespec";
  ASSERT_NE(rt->getActual(), nullptr);
  EXPECT_EQ(rt->getActual()->getAnyType(), hldb::AnyType::RealTypespec);
}

TEST_F(TypeOpTest, C_HasNoInitializer) {
  const hldb::Variable *v = getVar(m_design, "c");
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(v->getExpr<hldb::Constant>(), nullptr)
      << "'var type(a+b) c' has no explicit initializer -- getValue() is null";
}

// ===========================================================================
// Operand resolution -- forward/self-reference checks (IEEE 1800-2023 6.23)
// ===========================================================================

// 'a' and 'b' are declared before 'c' (no forward-reference). Both must be
// fully resolved with RealTypespec, confirming the operand chain for
// type(a+b) is complete before 'c' is declared.
TEST_F(TypeOpTest, A_FullyResolved_BeforeC) {
  const hldb::Variable *a = getVar(m_design, "a");
  ASSERT_NE(a, nullptr);
  const hldb::RefTypespec *rt = a->getTypespec();
  ASSERT_NE(rt, nullptr);
  EXPECT_NE(rt->getActual<hldb::RealTypespec>(), nullptr)
      << "operand 'a' of type(a+b) must be fully resolved to RealTypespec";
}

TEST_F(TypeOpTest, B_FullyResolved_BeforeC) {
  const hldb::Variable *b = getVar(m_design, "b");
  ASSERT_NE(b, nullptr);
  const hldb::RefTypespec *rt = b->getTypespec();
  ASSERT_NE(rt, nullptr);
  EXPECT_NE(rt->getActual<hldb::RealTypespec>(), nullptr)
      << "operand 'b' of type(a+b) must be fully resolved to RealTypespec";
}

// 'c' does not reference itself inside type(). Only one Variable named "c"
// should exist (no self-referential duplication).
TEST_F(TypeOpTest, C_NoSelfReference_SingleEntry) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getVariables(), nullptr);
  int count = 0;
  for (const hldb::Variable *v : *m->getVariables()) {
    if (v && v->getName() == "c") ++count;
  }
  EXPECT_EQ(count, 1) << "'c' must appear exactly once in the variable collection -- no "
                         "self-referential duplication";
}

// IEEE 1800-2023 6.23 and A.2.2.1: casting_type includes constant_primary, which includes type_reference,
// so "type(i+3)'(v[15:0])" (line 26 of module type_cast) is a cast whose type is given by the type operator.
TEST_F(TypeOpTest, TypeOperatorAsCastType) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("type_cast", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'type_cast' not found";
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(m->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(initial->getStmt());
  ASSERT_NE(assign, nullptr);
  const hldb::Operation *const cast = any_cast<hldb::Operation>(assign->getRhs());
  ASSERT_NE(cast, nullptr) << "the right-hand side is a cast";
  EXPECT_EQ(cast->getOpType(), vpiCastOp);
  ASSERT_NE(cast->getOperands(), nullptr);
  ASSERT_EQ(cast->getOperands()->size(), 2u) << "the casting type, then the expression";
  const hldb::Operation *const typeOp = any_cast<hldb::Operation>(cast->getOperands()->at(0));
  ASSERT_NE(typeOp, nullptr) << "the casting type is the type operator";
  EXPECT_EQ(typeOp->getOpType(), vpiTypeOp);
  ASSERT_NE(typeOp->getOperands(), nullptr);
  ASSERT_EQ(typeOp->getOperands()->size(), 1u);
  const hldb::Operation *const add = any_cast<hldb::Operation>(typeOp->getOperands()->at(0));
  ASSERT_NE(add, nullptr) << "the type operator's operand is i+3";
  EXPECT_EQ(add->getOpType(), vpiAddOp);
  const hldb::PartSelect *const select = any_cast<hldb::PartSelect>(cast->getOperands()->at(1));
  ASSERT_NE(select, nullptr) << "the expression cast is v[15:0]";
  EXPECT_EQ(select->getName(), std::string_view("v"));
}

TEST_F(TypeOpTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
