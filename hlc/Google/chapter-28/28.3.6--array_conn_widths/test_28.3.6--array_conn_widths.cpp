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

// IEEE 1800-2023 Sec 28.3.6: for an array of instances, a terminal expression with the bit length
//   of the
// single-instance terminal "shall be connected to each single-instance port"; otherwise "each
//   instance
// shall get a part-select of the port expression", and "The LSB of the port expression shall be
// connected to the instance corresponding to the right-hand index of the array range." Syntax 28-1:
// output_terminal is a net_lvalue (a concatenation is allowed), input and enable terminals are
// expressions. Checked: the terminal expressions of the three arrays as written (part-selects,
// concatenations, bit-select, scalar), and the per-instance bits in an elaborated model.
// Source: tests/Google/chapter-28/28.3.6--array_conn_widths.sv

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

class ArrayConnWidthsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.6--array_conn_widths.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.3.6--array_conn_widths.sv") &&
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

// Terminal 'index' of the element of array 'name'.
static const hldb::Any *term(std::string_view name, size_t index) {
  const hldb::Primitive *const elem = ArrayConnWidthsTest::arrayElem(ArrayConnWidthsTest::getPrimArray("top", name));
  if ((elem == nullptr) || (elem->getPrimTerms() == nullptr) || (index >= elem->getPrimTerms()->size())) {
    return nullptr;
  }
  return elem->getPrimTerms()->at(index)->getExpr();
}

// 'expr' is the part-select net[left:right].
static ::testing::AssertionResult partSelect(const hldb::Any *expr, std::string_view net, std::string_view left,
                                             std::string_view right) {
  const hldb::PartSelect *const ps = any_cast<hldb::PartSelect>(expr);
  if ((ps == nullptr) || (ps->getRange() == nullptr)) return ::testing::AssertionFailure() << "not a part-select";
  if (!ArrayConnWidthsTest::refersTo(ps, "top", net)) return ::testing::AssertionFailure() << "not a select of " << net;
  if ((ArrayConnWidthsTest::exprText(ps->getRange()->getLeftExpr()) != left) ||
      (ArrayConnWidthsTest::exprText(ps->getRange()->getRightExpr()) != right)) {
    return ::testing::AssertionFailure() << "wrong bounds";
  }
  return ::testing::AssertionSuccess();
}

// 'expr' is the bit-select net[index].
static ::testing::AssertionResult bitSelect(const hldb::Any *expr, std::string_view net, std::string_view index) {
  const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
  if (bs == nullptr) return ::testing::AssertionFailure() << "not a bit-select";
  if (!ArrayConnWidthsTest::refersTo(bs, "top", net)) return ::testing::AssertionFailure() << "not a select of " << net;
  if (ArrayConnWidthsTest::exprText(bs->getIndex()) != index) return ::testing::AssertionFailure() << "wrong index";
  return ::testing::AssertionSuccess();
}

// The operands of the concatenation 'expr', or an empty list.
static std::vector<const hldb::Any *> concat(const hldb::Any *expr) {
  const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
  if ((op == nullptr) || (op->getOpType() != vpiConcatOp) || (op->getOperands() == nullptr)) return {};
  return std::vector<const hldb::Any *>(op->getOperands()->begin(), op->getOperands()->end());
}

// CHK1: b[3:0]: output o8[7:4], input {a4[0], a4[1], a4[2], a4[3]}, enable en for every instance.
TEST_F(ArrayConnWidthsTest, PartSelectConcatAndScalar) {
  EXPECT_TRUE(partSelect(term("b", 0), "o8", "7", "4"));
  const std::vector<const hldb::Any *> in = concat(term("b", 1));
  ASSERT_EQ(in.size(), 4u);
  for (size_t i = 0; i < 4; ++i) EXPECT_TRUE(bitSelect(in[i], "a4", std::to_string(i))) << i;
  EXPECT_TRUE(refersTo(term("b", 2), "top", "en"));
  EXPECT_NE(any_cast<hldb::RefObj>(term("b", 2)), nullptr);
}

// CHK2: n[1:0]: output {x, y} (a net_lvalue concatenation), input a8[0] for every instance.
TEST_F(ArrayConnWidthsTest, ConcatOutputSharedBit) {
  const std::vector<const hldb::Any *> out = concat(term("n", 0));
  ASSERT_EQ(out.size(), 2u);
  EXPECT_TRUE(refersTo(out[0], "top", "x"));
  EXPECT_TRUE(refersTo(out[1], "top", "y"));
  EXPECT_TRUE(bitSelect(term("n", 1), "a8", "0"));
}

// CHK3: f[0:1]: output o8[1:0], input a8[3:2], enable e2.
TEST_F(ArrayConnWidthsTest, AscendingArrayTerminals) {
  EXPECT_TRUE(partSelect(term("f", 0), "o8", "1", "0"));
  EXPECT_TRUE(partSelect(term("f", 1), "a8", "3", "2"));
  EXPECT_TRUE(refersTo(term("f", 2), "top", "e2"));
  const hldb::PrimitiveArray *const f = getPrimArray("top", "f");
  ASSERT_NE(f, nullptr);
  ASSERT_NE(f->getRanges(), nullptr);
  ASSERT_EQ(f->getRanges()->size(), 1u);
  const hldb::Range *const r = f->getRanges()->front();
  EXPECT_EQ(exprText(r->getLeftExpr()), "0");
  EXPECT_EQ(exprText(r->getRightExpr()), "1");
}

// CHK1-CHK3: the element types, terminal directions and the nets.
TEST_F(ArrayConnWidthsTest, ElementsAndNets) {
  const std::tuple<const char *, int32_t, std::vector<int32_t>> cases[] = {
      {"b", vpiBufif1Prim, {vpiOutput, vpiInput, vpiInput}},
      {"n", vpiNotPrim, {vpiOutput, vpiInput}},
      {"f", vpiNotif0Prim, {vpiOutput, vpiInput, vpiInput}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const elem = arrayElem(getPrimArray("top", std::get<0>(c)));
    ASSERT_NE(elem, nullptr) << std::get<0>(c);
    EXPECT_EQ(elem->getPrimType(), std::get<1>(c)) << std::get<0>(c);
    ASSERT_NE(elem->getPrimTerms(), nullptr) << std::get<0>(c);
    ASSERT_EQ(elem->getPrimTerms()->size(), std::get<2>(c).size()) << std::get<0>(c);
    for (size_t i = 0; i < std::get<2>(c).size(); ++i) {
      EXPECT_EQ(elem->getPrimTerms()->at(i)->getDirection(), std::get<2>(c)[i]) << std::get<0>(c) << " " << i;
    }
  }
  for (const char *const name : {"o8", "a8"}) expectNet("top", name, vpiWire, "7", "0");
  expectNet("top", "a4", vpiWire, "3", "0");
  expectNet("top", "e2", vpiWire, "1", "0");
  for (const char *const name : {"x", "y", "en"}) expectNet("top", name, vpiWire);
}

// The instance 'name' (for example "b[0]") of array 'array', or nullptr.
static const hldb::Primitive *instance(std::string_view array, std::string_view name) {
  const hldb::PrimitiveArray *const a = ArrayConnWidthsTest::getPrimArray("top", array);
  if ((a == nullptr) || (a->getPrimitives() == nullptr)) return nullptr;
  for (const hldb::Primitive *const p : *a->getPrimitives()) {
    if (p->getName() == name) return p;
  }
  return nullptr;
}

// Terminal 'index' of instance 'p', or nullptr.
static const hldb::Any *instTerm(const hldb::Primitive *p, size_t index) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr) || (index >= p->getPrimTerms()->size())) return nullptr;
  return p->getPrimTerms()->at(index)->getExpr();
}

// CHK1/CHK3: per instance, the LSB goes to the right-hand index: b[0] drives o8[4] from a4[3] (the
// last operand of the concatenation), b[3] drives o8[7] from a4[0], f[1] drives o8[0] from a8[2]
// (only in an elaborated model).
TEST_F(ArrayConnWidthsTest, LsbToRightHandIndex) {
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const hldb::PrimitiveArray *const b = getPrimArray("top", "b");
  ASSERT_NE(b, nullptr);
  ASSERT_NE(b->getPrimitives(), nullptr);
  EXPECT_EQ(b->getPrimitives()->size(), 4u);
  const hldb::PrimitiveArray *const f = getPrimArray("top", "f");
  ASSERT_NE(f, nullptr);
  ASSERT_NE(f->getPrimitives(), nullptr);
  EXPECT_EQ(f->getPrimitives()->size(), 2u);
  const std::tuple<const char *, const char *, const char *, const char *, const char *> cases[] = {
      {"b", "b[0]", "4", "a4", "3"},
      {"b", "b[3]", "7", "a4", "0"},
      {"f", "f[1]", "0", "a8", "2"},
      {"f", "f[0]", "1", "a8", "3"}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = instance(std::get<0>(c), std::get<1>(c));
    ASSERT_NE(p, nullptr) << std::get<1>(c);
    EXPECT_TRUE(bitSelect(instTerm(p, 0), "o8", std::get<2>(c))) << std::get<1>(c);
    EXPECT_TRUE(bitSelect(instTerm(p, 1), std::get<3>(c), std::get<4>(c))) << std::get<1>(c);
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(ArrayConnWidthsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
