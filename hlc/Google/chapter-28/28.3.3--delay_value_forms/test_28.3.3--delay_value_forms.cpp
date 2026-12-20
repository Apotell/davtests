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

// IEEE 1800-2023 Sec 28.3.3: an optional delay specification gives the propagation delay of the
//   gates
// in a declaration. A.2.2.3: delay2 ::= # delay_value | # ( mintypmax_expression [ ,
// mintypmax_expression ] ), delay_value ::= unsigned_number | real_number | ps_identifier |
// time_literal | 1step. Checked: a real number (#2.5), a time literal (#3ns), a parameter without
// parentheses (#P), a constant expression in parentheses (#(P * 2)) and a real parameter in a pair
//   of
// delays, each with its value or its binding to the parameter.
// Source: tests/Google/chapter-28/28.3.3--delay_value_forms.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/bit_typespec.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/delay_term.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/gate.h>
#include <hldb/gate_array.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/primitive_array.h>
#include <hldb/range.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/switch_array.h>
#include <hldb/switch_tran.h>
#include <hldb/typedef.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class DelayValueFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.3--delay_value_forms.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Net, variable or port 'name' declared in module 'mod'.
  static const hldb::Any *getDecl(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    if (m == nullptr) return nullptr;
    if (const hldb::Net *const n = hldb::findByName<hldb::Net>(name, m->getNets())) return n;
    if (const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, m->getVariables())) return v;
    return hldb::findByName<hldb::Port>(name, m->getPorts());
  }

  // Strips every select and returns what the innermost reference is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return nullptr;
    }
    return nullptr;
  }

  // Named gate or switch instance 'name' of module 'mod'.
  static const hldb::Primitive *getPrim(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Primitive>(name, m->getPrimitives());
  }

  // Text of a constant, a reference, or a min:typ:max expression.
  static std::string exprText(const hldb::Any *expr) {
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(expr)) return std::string(c->getDecompile());
    if (const hldb::RefObj *const r = any_cast<hldb::RefObj>(expr)) return std::string(r->getName());
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiMinTypMaxOp) && (op->getOperands() != nullptr)) {
        std::string text;
        for (const hldb::Any *const o : *op->getOperands()) text += (text.empty() ? "" : ":") + exprText(o);
        return text;
      }
    }
    return "?";
  }

  // The delay expressions of a primitive, as text, in order.
  static std::vector<std::string> delays(const hldb::Primitive *p) {
    std::vector<std::string> result;
    if ((p == nullptr) || (p->getDelays() == nullptr)) return result;
    for (const hldb::Any *const d : *p->getDelays()) result.emplace_back(exprText(d));
    return result;
  }

  // Terminals of 'p' in order: the declaration each refers to (empty name: not checked) and its direction.
  static void expectTerms(const hldb::Primitive *p, std::string_view mod,
                          const std::vector<std::pair<std::string_view, int32_t>> &terms) {
    ASSERT_NE(p, nullptr);
    ASSERT_NE(p->getPrimTerms(), nullptr) << p->getName();
    ASSERT_EQ(p->getPrimTerms()->size(), terms.size()) << p->getName();
    for (size_t i = 0; i < terms.size(); ++i) {
      const hldb::PrimTerm *const term = p->getPrimTerms()->at(i);
      EXPECT_EQ(term->getTermIndex(), static_cast<int32_t>(i)) << p->getName() << " terminal " << i;
      EXPECT_EQ(term->getDirection(), terms[i].second) << p->getName() << " terminal " << i;
      if (!terms[i].first.empty()) {
        const hldb::Any *const decl = getDecl(mod, terms[i].first);
        ASSERT_NE(decl, nullptr) << terms[i].first;
        EXPECT_EQ(rootActual(term->getExpr()), decl) << p->getName() << " terminal " << i;
      }
    }
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// The parameter 'name' of top.
static const hldb::Parameter *param(std::string_view name) {
  const hldb::Module *const m = DelayValueFormsTest::getModule("top");
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, m->getParameters());
}

// 'expr' is a reference bound to the parameter 'name'.
static ::testing::AssertionResult refersToParam(const hldb::Any *expr, std::string_view name) {
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
  if (ref == nullptr) return ::testing::AssertionFailure() << "not a reference";
  if ((param(name) == nullptr) || (ref->getActual() != param(name))) {
    return ::testing::AssertionFailure() << "not bound to parameter " << name;
  }
  return ::testing::AssertionSuccess();
}

// CHK1: the delay of g1 is the real number 2.5.
TEST_F(DelayValueFormsTest, RealNumber) {
  const hldb::Primitive *const p = getPrim("top", "g1");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiAndPrim);
  ASSERT_NE(p->getDelays(), nullptr);
  ASSERT_EQ(p->getDelays()->size(), 1u);
  const hldb::Constant *const c = any_cast<hldb::Constant>(p->getDelays()->front());
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiRealConst);
  EXPECT_EQ(exprText(c), "2.5");
}

// CHK2: the delay of g2 is the time literal 3ns.
TEST_F(DelayValueFormsTest, TimeLiteral) {
  const hldb::Primitive *const p = getPrim("top", "g2");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiOrPrim);
  EXPECT_EQ(delays(p), std::vector<std::string>({"3ns"}));
}

// CHK3: #P is a delay_value given by the parameter P.
TEST_F(DelayValueFormsTest, ParameterIdentifier) {
  const hldb::Primitive *const p = getPrim("top", "g3");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiNorPrim);
  ASSERT_NE(p->getDelays(), nullptr);
  ASSERT_EQ(p->getDelays()->size(), 1u);
  EXPECT_TRUE(refersToParam(p->getDelays()->front(), "P"));
}

// CHK4: #(P * 2) is one delay, the product of the parameter P and 2.
TEST_F(DelayValueFormsTest, ConstantExpression) {
  const hldb::Primitive *const p = getPrim("top", "g4");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiXorPrim);
  ASSERT_NE(p->getDelays(), nullptr);
  ASSERT_EQ(p->getDelays()->size(), 1u);
  const hldb::Operation *const op = any_cast<hldb::Operation>(p->getDelays()->front());
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiMultOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  EXPECT_TRUE(refersToParam(op->getOperands()->at(0), "P"));
  EXPECT_EQ(exprText(op->getOperands()->at(1)), "2");
}

// CHK5: the rise delay is the real parameter R and the fall delay the parameter P.
TEST_F(DelayValueFormsTest, ParameterPair) {
  const hldb::Primitive *const p = getPrim("top", "g5");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiNandPrim);
  ASSERT_NE(p->getDelays(), nullptr);
  ASSERT_EQ(p->getDelays()->size(), 2u);
  EXPECT_TRUE(refersToParam(p->getDelays()->at(0), "R"));
  EXPECT_TRUE(refersToParam(p->getDelays()->at(1), "P"));
}

// The parameters P = 3 and R = 1.5 (a real localparam), and the terminals of every gate.
TEST_F(DelayValueFormsTest, DeclarationsAndTerminals) {
  ASSERT_NE(param("P"), nullptr);
  ASSERT_NE(param("R"), nullptr);
  EXPECT_EQ(exprText(param("P")->getExpr()), "3");
  EXPECT_EQ(exprText(param("R")->getExpr()), "1.5");
  EXPECT_TRUE(param("R")->getLocalParam());
  EXPECT_NE(hldb::getTypespec<hldb::RealTypespec>(param("R")), nullptr);
  const char *const outs[] = {"o1", "o2", "o3", "o4", "o5"};
  for (int i = 0; i < 5; ++i) {
    const std::string name = "g" + std::to_string(i + 1);
    expectTerms(getPrim("top", name), "top", {{outs[i], vpiOutput}, {"a", vpiInput}, {"b", vpiInput}});
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(DelayValueFormsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
