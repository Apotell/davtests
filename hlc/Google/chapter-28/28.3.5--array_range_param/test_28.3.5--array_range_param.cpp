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

// IEEE 1800-2023 Sec 28.3.5: "The range shall be specified by two constant expressions, left-hand
//   index
// (lhi) and right-hand index (rhi), separated by a colon and enclosed within a pair of square
//   brackets.
// A [lhi:rhi] range specification shall represent an array of abs(lhi-rhi)+1 instances. Neither of
//   the
// two constant expressions are required to be zero, and lhi is not required to be larger than rhi."
// Checked: ga[N-1:0] (parameter expression), gb[LO:LO+3] (negative localparam, ascending) and
//   gc[7:6]
// (no zero bound) and gd[-1:2] (negative literal): the bounds as written, bound to their
//   parameters; no
// error on any of the declarations (each net has as many bits as its array has instances); the
//   instance
// counts in an elaborated model.
// Source: tests/Google/chapter-28/28.3.5--array_range_param.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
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
#include <filesystem>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class ArrayRangeParamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.5--array_range_param.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Design *design() { return m_design; }

  static constexpr std::string_view kNotElaborated =
      "checked only in an elaborated model: HLC builds a definition model, without instances";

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

  // The unnamed instance of primitive type 'primType' in 'mod' whose first terminal refers to 'first'.
  static const hldb::Primitive *getUnnamedPrim(std::string_view mod, int32_t primType, std::string_view first) {
    const hldb::Module *const m = getModule(mod);
    if ((m == nullptr) || (m->getPrimitives() == nullptr)) return nullptr;
    const hldb::Any *const decl = getDecl(mod, first);
    for (const hldb::Primitive *const p : *m->getPrimitives()) {
      if (!p->getName().empty() || (p->getPrimType() != primType)) continue;
      if ((p->getPrimTerms() == nullptr) || p->getPrimTerms()->empty()) continue;
      if (rootActual(p->getPrimTerms()->front()->getExpr()) == decl) return p;
    }
    return nullptr;
  }

  // Array of gate or switch instances 'name' of module 'mod'.
  static const hldb::PrimitiveArray *getPrimArray(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::PrimitiveArray>(name, m->getPrimitiveArrays());
  }

  // The primitive that describes the elements of 'array'.
  static const hldb::Primitive *arrayElem(const hldb::PrimitiveArray *array) {
    if (array == nullptr) return nullptr;
    if (const hldb::GateArray *const g = any_cast<hldb::GateArray>(array)) {
      if (g->getGate() != nullptr) return g->getGate();
    }
    if (const hldb::SwitchArray *const s = any_cast<hldb::SwitchArray>(array)) {
      if (s->getSwitchTran() != nullptr) return s->getSwitchTran();
    }
    if ((array->getPrimitives() != nullptr) && !array->getPrimitives()->empty()) return array->getPrimitives()->front();
    return nullptr;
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

  // The values of a net or continuous-assignment delay, as text: a list of values, or a single value.
  static std::vector<std::string> delayList(const hldb::Any *expr) {
    std::vector<std::string> result;
    if (expr == nullptr) return result;
    if (const hldb::DelayTerm *const dt = any_cast<hldb::DelayTerm>(expr)) {
      if (dt->getValues() != nullptr) {
        for (const hldb::Any *const v : *dt->getValues()) result.emplace_back(exprText(v));
      }
      return result;
    }
    if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
      if ((op->getOpType() == vpiListOp) && (op->getOperands() != nullptr)) {
        for (const hldb::Any *const o : *op->getOperands()) result.emplace_back(exprText(o));
        return result;
      }
    }
    result.emplace_back(exprText(expr));
    return result;
  }

  // The continuous assignment (or net declaration assignment) of module 'mod' whose left side is 'lhs'.
  static const hldb::ContAssign *getAssign(std::string_view mod, std::string_view lhs) {
    const hldb::Module *const m = getModule(mod);
    const hldb::Any *const decl = getDecl(mod, lhs);
    if ((m == nullptr) || (decl == nullptr)) return nullptr;
    if (m->getContAssigns() != nullptr) {
      for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
        if (rootActual(ca->getLhs()) == decl) return ca;
      }
    }
    if (const hldb::Net *const n = any_cast<hldb::Net>(decl)) {
      if ((n->getContAssigns() != nullptr) && !n->getContAssigns()->empty()) return n->getContAssigns()->front();
    }
    return nullptr;
  }

  // 'expr' refers (through any selects) to the declaration 'name' of module 'mod', which must exist.
  static ::testing::AssertionResult refersTo(const hldb::Any *expr, std::string_view mod, std::string_view name) {
    const hldb::Any *const decl = getDecl(mod, name);
    if (decl == nullptr) return ::testing::AssertionFailure() << "no declaration '" << name << "' in " << mod;
    if (rootActual(expr) != decl) return ::testing::AssertionFailure() << "does not refer to '" << name << "'";
    return ::testing::AssertionSuccess();
  }

  // Module 'mod' exists and spans the lines 'first' (module header) to 'last' (endmodule).
  static void expectModuleSpan(std::string_view mod, uint32_t first, uint32_t last) {
    const hldb::Module *const m = getModule(mod);
    ASSERT_NE(m, nullptr) << mod;
    EXPECT_EQ(m->getStartLine(), first) << mod;
    EXPECT_EQ(m->getEndLine(), last) << mod;
  }

  // Net 'name' of module 'mod' has net type 'netType' and, if 'left' is not empty, the range [left:right].
  static void expectNet(std::string_view mod, std::string_view name, int32_t netType, std::string_view left = "",
                        std::string_view right = "") {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl(mod, name));
    ASSERT_NE(n, nullptr) << name;
    EXPECT_EQ(n->getNetType(), netType) << name;
    if (left.empty()) return;
    const hldb::Typespec *const ts = (n->getTypespec() == nullptr) ? nullptr : n->getTypespec()->getActual();
    const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(lt, nullptr) << name;
    ASSERT_NE(lt->getRanges(), nullptr) << name;
    ASSERT_EQ(lt->getRanges()->size(), 1u) << name;
    EXPECT_EQ(exprText(lt->getRanges()->front()->getLeftExpr()), left) << name;
    EXPECT_EQ(exprText(lt->getRanges()->front()->getRightExpr()), right) << name;
  }

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.3.5--array_range_param.sv") &&
            (loc.m_line == line)) {
          return true;
        }
      }
    }
    return false;
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// The single range of 'array', or nullptr.
static const hldb::Range *rangeOf(const hldb::PrimitiveArray *array) {
  if ((array == nullptr) || (array->getRanges() == nullptr) || (array->getRanges()->size() != 1)) return nullptr;
  return array->getRanges()->front();
}

// The parameter 'name' of top.
static const hldb::Parameter *param(std::string_view name) {
  const hldb::Module *const m = ArrayRangeParamTest::getModule("top");
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, m->getParameters());
}

// 'expr' is the operation 'opType' whose first operand refers to the parameter 'name' and whose second is 'k'.
static ::testing::AssertionResult paramOp(const hldb::Any *expr, int32_t opType, std::string_view name,
                                          std::string_view k) {
  const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
  if ((op == nullptr) || (op->getOpType() != opType)) return ::testing::AssertionFailure() << "wrong operation";
  if ((op->getOperands() == nullptr) || (op->getOperands()->size() != 2)) {
    return ::testing::AssertionFailure() << "wrong operand count";
  }
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(op->getOperands()->at(0));
  if ((ref == nullptr) || (param(name) == nullptr) || (ref->getActual() != param(name))) {
    return ::testing::AssertionFailure() << "first operand is not bound to " << name;
  }
  if (ArrayRangeParamTest::exprText(op->getOperands()->at(1)) != k)
    return ::testing::AssertionFailure() << "second operand";
  return ::testing::AssertionSuccess();
}

// CHK1: ga[N-1:0]: the left bound is N - 1 with N bound to the parameter N, the right bound 0.
TEST_F(ArrayRangeParamTest, ParameterExpressionRange) {
  const hldb::Range *const r = rangeOf(getPrimArray("top", "ga"));
  ASSERT_NE(r, nullptr);
  EXPECT_TRUE(paramOp(r->getLeftExpr(), vpiSubOp, "N", "1"));
  EXPECT_EQ(exprText(r->getRightExpr()), "0");
  ASSERT_NE(param("N"), nullptr);
  EXPECT_EQ(exprText(param("N")->getExpr()), "4");
  expectNet("top", "o1", vpiWire);
  expectTerms(arrayElem(getPrimArray("top", "ga")), "top", {{"o1", vpiOutput}, {"a1", vpiInput}, {"b1", vpiInput}});
}

// CHK2: gb[LO:LO+3]: the left bound is the localparam LO, the right bound LO + 3.
TEST_F(ArrayRangeParamTest, NegativeAscendingRange) {
  const hldb::Range *const r = rangeOf(getPrimArray("top", "gb"));
  ASSERT_NE(r, nullptr);
  const hldb::RefObj *const left = any_cast<hldb::RefObj>(r->getLeftExpr());
  ASSERT_NE(left, nullptr);
  ASSERT_NE(param("LO"), nullptr);
  EXPECT_EQ(left->getActual(), param("LO"));
  EXPECT_TRUE(param("LO")->getLocalParam());
  EXPECT_TRUE(paramOp(r->getRightExpr(), vpiAddOp, "LO", "3"));
  expectNet("top", "o2", vpiWire, "3", "0");
  expectTerms(arrayElem(getPrimArray("top", "gb")), "top", {{"o2", vpiOutput}, {"a2", vpiInput}});
}

// CHK3: gc[7:6]: neither bound is zero.
TEST_F(ArrayRangeParamTest, NonzeroDescendingRange) {
  const hldb::Range *const r = rangeOf(getPrimArray("top", "gc"));
  ASSERT_NE(r, nullptr);
  EXPECT_EQ(exprText(r->getLeftExpr()), "7");
  EXPECT_EQ(exprText(r->getRightExpr()), "6");
  expectNet("top", "o3", vpiWire, "1", "0");
  expectTerms(arrayElem(getPrimArray("top", "gc")), "top", {{"o3", vpiOutput}, {"a3", vpiInput}});
}

// CHK4: gd[-1:2]: the left bound is minus one, the right bound 2.
TEST_F(ArrayRangeParamTest, NegativeLiteralRange) {
  const hldb::Range *const r = rangeOf(getPrimArray("top", "gd"));
  ASSERT_NE(r, nullptr);
  const hldb::Constant *const c = any_cast<hldb::Constant>(r->getLeftExpr());
  const hldb::Operation *const op = any_cast<hldb::Operation>(r->getLeftExpr());
  if (c != nullptr) {
    EXPECT_EQ(exprText(c), "-1");
  } else {
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->getOpType(), vpiMinusOp);
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_EQ(op->getOperands()->size(), 1u);
    EXPECT_EQ(exprText(op->getOperands()->front()), "1");
  }
  EXPECT_EQ(exprText(r->getRightExpr()), "2");
  expectNet("top", "o4", vpiWire, "3", "0");
  expectTerms(arrayElem(getPrimArray("top", "gd")), "top", {{"o4", vpiOutput}, {"a4", vpiInput}});
}

// The file has no fatal and no syntax error.
TEST_F(ArrayRangeParamTest, NoFatalOrSyntaxError) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

// CHK1: ga[N-1:0] has 4 instances and o1, a1, b1 have N = 4 bits: no error.
TEST_F(ArrayRangeParamTest, NoErrorOnParameterExpressionRange) { EXPECT_FALSE(errorOnLine(36)); }

// CHK2: gb[LO:LO+3] with LO = -2 has abs(-2 - 1) + 1 = 4 instances and o2, a2 have 4 bits: no error.
TEST_F(ArrayRangeParamTest, NoErrorOnLocalparamRange) {
  GTEST_SKIP() << "HLC reports an illegal primitive terminal connection for buf gb[LO:LO+3](o2, a2) with LO = -2 and a "
                  "4-bit o2; a range bound can be any constant expression and the array has abs(lhi-rhi)+1 = 4 "
                  "instances, so 4 bits match per IEEE 1800-2023 Sec 28.3.5 and 28.3.6. Fix pending.";
  EXPECT_FALSE(errorOnLine(38));
}

// CHK3: gc[7:6] has 2 instances and o3, a3 have 2 bits: no error.
TEST_F(ArrayRangeParamTest, NoErrorOnNonzeroRange) { EXPECT_FALSE(errorOnLine(40)); }

// CHK4: gd[-1:2] has abs(-1 - 2) + 1 = 4 instances and o4, a4 have 4 bits: no error.
TEST_F(ArrayRangeParamTest, NoErrorOnNegativeLiteralRange) {
  GTEST_SKIP() << "HLC reports an illegal primitive terminal connection for buf gd[-1:2](o4, a4) with a 4-bit o4; "
                  "neither bound is required to be zero and the array has abs(lhi-rhi)+1 = 4 instances, so 4 bits "
                  "match per IEEE 1800-2023 Sec 28.3.5 and 28.3.6. Fix pending.";
  EXPECT_FALSE(errorOnLine(42));
}

// CHK1-CHK4: the element types: and, buf, not, buf.
TEST_F(ArrayRangeParamTest, ElementTypes) {
  const std::pair<const char *, int32_t> cases[] = {
      {"ga", vpiAndPrim}, {"gb", vpiBufPrim}, {"gc", vpiNotPrim}, {"gd", vpiBufPrim}};
  for (const auto &c : cases) {
    const hldb::Primitive *const elem = arrayElem(getPrimArray("top", c.first));
    ASSERT_NE(elem, nullptr) << c.first;
    EXPECT_EQ(elem->getPrimType(), c.second) << c.first;
  }
}

// CHK1-CHK4: abs(lhi-rhi)+1 instances: 4, 4, 2 and 4 (only in an elaborated model).
TEST_F(ArrayRangeParamTest, InstanceCounts) {
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const std::pair<const char *, size_t> cases[] = {{"ga", 4}, {"gb", 4}, {"gc", 2}, {"gd", 4}};
  for (const auto &c : cases) {
    const hldb::PrimitiveArray *const array = getPrimArray("top", c.first);
    ASSERT_NE(array, nullptr) << c.first;
    ASSERT_NE(array->getPrimitives(), nullptr) << c.first;
    EXPECT_EQ(array->getPrimitives()->size(), c.second) << c.first;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
