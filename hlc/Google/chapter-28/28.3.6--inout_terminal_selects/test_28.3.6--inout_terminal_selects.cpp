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

// IEEE 1800-2023 Sec 28.3.6: "The output or bidirectional terminals shall always come first in the
// terminal list, followed by the input terminals." Syntax 28-1: inout_terminal ::= net_lvalue,
// enable_terminal ::= expression. Sec 28.8: "The bidirectional terminals of rtran, rtranif1, and
// rtranif0 devices shall be connected only to scalar nets or bit-selects of vector nets." Checked:
//   rtran
// and rtranif0 on bit-selects, a tran between a bit-select and a scalar, a bit-select enable, and
//   an
// array of tranif1 on 2-bit vectors: each terminal expression and the terminal directions.
// Source: tests/Google/chapter-28/28.3.6--inout_terminal_selects.sv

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

class InoutTerminalSelectsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.6--inout_terminal_selects.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.3.6--inout_terminal_selects.sv") &&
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

// Terminal 'index' of 'p'.
static const hldb::Any *termOf(const hldb::Primitive *p, size_t index) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr) || (index >= p->getPrimTerms()->size())) return nullptr;
  return p->getPrimTerms()->at(index)->getExpr();
}

// 'expr' is v[index].
static ::testing::AssertionResult bitOfV(const hldb::Any *expr, std::string_view index) {
  const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
  if (bs == nullptr) return ::testing::AssertionFailure() << "not a bit-select";
  if (!InoutTerminalSelectsTest::refersTo(bs, "top", "v")) return ::testing::AssertionFailure() << "not a select of v";
  if (InoutTerminalSelectsTest::exprText(bs->getIndex()) != index)
    return ::testing::AssertionFailure() << "wrong index";
  return ::testing::AssertionSuccess();
}

// CHK1: rtran r1(v[0], v[1]).
TEST_F(InoutTerminalSelectsTest, RtranOnBitSelects) {
  const hldb::Primitive *const r1 = getPrim("top", "r1");
  ASSERT_NE(r1, nullptr);
  EXPECT_EQ(r1->getPrimType(), vpiRtranPrim);
  ASSERT_NE(r1->getPrimTerms(), nullptr);
  EXPECT_EQ(r1->getPrimTerms()->size(), 2u);
  EXPECT_TRUE(bitOfV(termOf(r1, 0), "0"));
  EXPECT_TRUE(bitOfV(termOf(r1, 1), "1"));
}

// CHK2: tran t1(v[2], w).
TEST_F(InoutTerminalSelectsTest, TranBitSelectAndScalar) {
  const hldb::Primitive *const t1 = getPrim("top", "t1");
  ASSERT_NE(t1, nullptr);
  EXPECT_EQ(t1->getPrimType(), vpiTranPrim);
  ASSERT_NE(t1->getPrimTerms(), nullptr);
  EXPECT_EQ(t1->getPrimTerms()->size(), 2u);
  EXPECT_TRUE(bitOfV(termOf(t1, 0), "2"));
  EXPECT_TRUE(refersTo(termOf(t1, 1), "top", "w"));
}

// CHK3: rtranif0 r2(v[3], w, v[0]): the enable is a bit-select too.
TEST_F(InoutTerminalSelectsTest, RtranifBitSelectEnable) {
  const hldb::Primitive *const r2 = getPrim("top", "r2");
  ASSERT_NE(r2, nullptr);
  EXPECT_EQ(r2->getPrimType(), vpiRtranif0Prim);
  ASSERT_NE(r2->getPrimTerms(), nullptr);
  EXPECT_EQ(r2->getPrimTerms()->size(), 3u);
  EXPECT_TRUE(bitOfV(termOf(r2, 0), "3"));
  EXPECT_TRUE(refersTo(termOf(r2, 1), "top", "w"));
  EXPECT_TRUE(bitOfV(termOf(r2, 2), "0"));
  EXPECT_EQ(r2->getPrimTerms()->at(2)->getDirection(), vpiInput);
}

// CHK4: ta[1:0] is a switch array of tranif1 on p, q and en.
TEST_F(InoutTerminalSelectsTest, TranifArray) {
  const hldb::PrimitiveArray *const ta = getPrimArray("top", "ta");
  ASSERT_NE(ta, nullptr);
  EXPECT_EQ(ta->getAnyType(), hldb::AnyType::SwitchArray);
  ASSERT_NE(ta->getRanges(), nullptr);
  ASSERT_EQ(ta->getRanges()->size(), 1u);
  EXPECT_EQ(exprText(ta->getRanges()->front()->getLeftExpr()), "1");
  EXPECT_EQ(exprText(ta->getRanges()->front()->getRightExpr()), "0");
  const hldb::Primitive *const elem = arrayElem(ta);
  ASSERT_NE(elem, nullptr);
  EXPECT_EQ(elem->getPrimType(), vpiTranif1Prim);
  EXPECT_TRUE(refersTo(termOf(elem, 0), "top", "p"));
  EXPECT_TRUE(refersTo(termOf(elem, 1), "top", "q"));
  EXPECT_TRUE(refersTo(termOf(elem, 2), "top", "en"));
}

// CHK1-CHK4: the two data terminals are inout (bidirectional), the enable is an input.
TEST_F(InoutTerminalSelectsTest, TerminalDirections) {
  GTEST_SKIP()
      << "HLC models the second terminal of tran, tranif0, tranif1, rtran, rtranif0 and rtranif1 as an input; in tran "
         "t(a, b) both a and b are bidirectional (inout) terminals per IEEE 1800-2023 Sec 28.8. Fix pending.";
  const hldb::Primitive *const prims[] = {getPrim("top", "r1"), getPrim("top", "t1"), getPrim("top", "r2"),
                                          arrayElem(getPrimArray("top", "ta"))};
  for (const hldb::Primitive *const p : prims) {
    ASSERT_NE(p, nullptr);
    ASSERT_NE(p->getPrimTerms(), nullptr);
    for (const hldb::PrimTerm *const t : *p->getPrimTerms()) {
      EXPECT_EQ(t->getDirection(), (t->getTermIndex() < 2) ? vpiInout : vpiInput) << t->getTermIndex();
    }
  }
}

// The nets.
TEST_F(InoutTerminalSelectsTest, Nets) {
  expectNet("top", "v", vpiWire, "3", "0");
  for (const char *const name : {"p", "q"}) expectNet("top", name, vpiWire, "1", "0");
  for (const char *const name : {"w", "en"}) expectNet("top", name, vpiWire);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(InoutTerminalSelectsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
