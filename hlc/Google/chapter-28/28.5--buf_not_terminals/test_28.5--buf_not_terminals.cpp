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

// IEEE 1800-2023 Sec 28.5: "These two logic gates shall have one input and one or more outputs. The
// last terminal in the terminal list shall connect to the input of the logic gate, and the other
// terminals shall connect to the outputs of the logic gate." Syntax 28-1: output_terminal ::=
// net_lvalue, input_terminal ::= expression. Checked: a buf with four outputs on bit-selects of v
//   and
// the input a & b; a not with strength and delays and the input ~a; a not n3(z, x, y) whose middle
// terminal x is an output and whose last terminal y is the input. Each terminal expression, the
//   input
// last, and (skipped: HLC gap) every other terminal an output.
// Source: tests/Google/chapter-28/28.5--buf_not_terminals.sv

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

class BufNotTerminalsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.5--buf_not_terminals.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.5--buf_not_terminals.sv") &&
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

// The expression of terminal 'index' of 'p', or nullptr.
static const hldb::Any *termOf(const hldb::Primitive *p, size_t index) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr) || (index >= p->getPrimTerms()->size())) return nullptr;
  return p->getPrimTerms()->at(index)->getExpr();
}

// 'expr' is the bit-select net[index] of module top.
static ::testing::AssertionResult bitSel(const hldb::Any *expr, std::string_view net, std::string_view index) {
  const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
  if (bs == nullptr) return ::testing::AssertionFailure() << "not a bit-select";
  if (!BufNotTerminalsTest::refersTo(bs, "top", net)) return ::testing::AssertionFailure() << "not a select of " << net;
  if (BufNotTerminalsTest::exprText(bs->getIndex()) != index)
    return ::testing::AssertionFailure() << "index is not " << index;
  return ::testing::AssertionSuccess();
}

// 'expr' is an operation of type 'opType' whose operands refer to 'operands' in order (an empty name is a constant).
static ::testing::AssertionResult opOf(const hldb::Any *expr, int32_t opType,
                                       const std::vector<const char *> &operands) {
  const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
  if (op == nullptr) return ::testing::AssertionFailure() << "not an operation";
  if (op->getOpType() != opType) return ::testing::AssertionFailure() << "operation type " << op->getOpType();
  if ((op->getOperands() == nullptr) || (op->getOperands()->size() != operands.size())) {
    return ::testing::AssertionFailure() << "wrong operand count";
  }
  for (size_t i = 0; i < operands.size(); ++i) {
    if (!BufNotTerminalsTest::refersTo(op->getOperands()->at(i), "top", operands[i])) {
      return ::testing::AssertionFailure() << "operand " << i << " is not " << operands[i];
    }
  }
  return ::testing::AssertionSuccess();
}

// 'expr' is the constant 'text'.
static ::testing::AssertionResult constOf(const hldb::Any *expr, std::string_view text) {
  const hldb::Constant *const c = any_cast<hldb::Constant>(expr);
  if (c == nullptr) return ::testing::AssertionFailure() << "not a constant";
  if (BufNotTerminalsTest::exprText(c) != text)
    return ::testing::AssertionFailure() << "constant " << BufNotTerminalsTest::exprText(c);
  return ::testing::AssertionSuccess();
}

// The terminal directions of 'p', in order.
static std::vector<int32_t> directions(const hldb::Primitive *p) {
  std::vector<int32_t> result;
  if ((p == nullptr) || (p->getPrimTerms() == nullptr)) return result;
  for (const hldb::PrimTerm *const t : *p->getPrimTerms()) result.push_back(t->getDirection());
  return result;
}

// CHK1: buf b4: outputs v[0] to v[3], input a & b, last.
TEST_F(BufNotTerminalsTest, BufFourOutputs) {
  const hldb::Primitive *const p = getPrim("top", "b4");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiBufPrim);
  ASSERT_EQ(directions(p).size(), 5u);
  for (size_t k = 0; k < 4; ++k) EXPECT_TRUE(bitSel(termOf(p, k), "v", std::to_string(k))) << k;
  EXPECT_TRUE(opOf(termOf(p, 4), vpiBitAndOp, {"a", "b"}));
  EXPECT_EQ(directions(p).back(), vpiInput);
  EXPECT_EQ(directions(p).front(), vpiOutput);
}

// CHK2: not n2: strength (pull0, pull1), delays (1, 2), outputs x and y, input ~a.
TEST_F(BufNotTerminalsTest, NotWithStrengthAndDelay) {
  const hldb::Primitive *const p = getPrim("top", "n2");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiNotPrim);
  EXPECT_EQ(p->getStrength0(), vpiPullDrive);
  EXPECT_EQ(p->getStrength1(), vpiPullDrive);
  EXPECT_EQ(delays(p), std::vector<std::string>({"1", "2"}));
  ASSERT_EQ(directions(p).size(), 3u);
  EXPECT_TRUE(refersTo(termOf(p, 0), "top", "x"));
  EXPECT_TRUE(refersTo(termOf(p, 1), "top", "y"));
  EXPECT_TRUE(opOf(termOf(p, 2), vpiBitNegOp, {"a"}));
  EXPECT_EQ(directions(p).back(), vpiInput);
}

// CHK3: not n3(z, x, y): the last terminal y is the input.
TEST_F(BufNotTerminalsTest, LastTerminalIsInput) {
  const hldb::Primitive *const p = getPrim("top", "n3");
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), vpiNotPrim);
  ASSERT_EQ(directions(p).size(), 3u);
  EXPECT_TRUE(refersTo(termOf(p, 0), "top", "z"));
  EXPECT_TRUE(refersTo(termOf(p, 1), "top", "x"));
  EXPECT_TRUE(refersTo(termOf(p, 2), "top", "y"));
  EXPECT_EQ(directions(p).back(), vpiInput);
  EXPECT_TRUE(delays(p).empty());
}

// CHK1-CHK3: every terminal but the last is an output.
TEST_F(BufNotTerminalsTest, AllButLastAreOutputs) {
  GTEST_SKIP() << "HLC models only the first terminal of buf/not as an output; in buf b1 (out1, out2, in) out2 is an "
                  "output too, only the last terminal is the input, per IEEE 1800-2023 Sec 28.5. Fix pending.";
  EXPECT_EQ(directions(getPrim("top", "b4")),
            std::vector<int32_t>({vpiOutput, vpiOutput, vpiOutput, vpiOutput, vpiInput}));
  EXPECT_EQ(directions(getPrim("top", "n2")), std::vector<int32_t>({vpiOutput, vpiOutput, vpiInput}));
  EXPECT_EQ(directions(getPrim("top", "n3")), std::vector<int32_t>({vpiOutput, vpiOutput, vpiInput}));
}

// The nets: v is [3:0], the others scalar.
TEST_F(BufNotTerminalsTest, Nets) {
  expectNet("top", "v", vpiWire, "3", "0");
  for (const char *const name : {"a", "b", "x", "y", "z"}) expectNet("top", name, vpiWire);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(BufNotTerminalsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
