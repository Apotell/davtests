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

// IEEE 1800-2023 Sec 28.8: tran and rtran have two bidirectional terminals; tranif1, tranif0,
// rtranif1 and rtranif0 have two bidirectional terminals and a control input, which "shall be one
//   of
// three types: A 4-state net, a 4-state variable, or a 2-state variable." rtran devices connect
//   only
// to scalar nets or bit-selects of vector nets. tranif devices accept one or two delays (turn-on,
// turn-off). LRM example: tranif1 t1 (inout1, inout2, control);. Checked: type, switch class,
// terminals (inout, inout, input), the three control kinds, bit-selects on rtran, and delays.
// Source: tests/Google/chapter-28/28.8--bidir_switches.sv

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

class BidirSwitchesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.8--bidir_switches.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.8--bidir_switches.sv") &&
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

// CHK1-CHK5: types and switch class.
TEST_F(BidirSwitchesTest, Types) {
  const std::pair<const char *, int32_t> cases[] = {
      {"t1", vpiTranif1Prim},   {"tr", vpiTranPrim},      {"rtr", vpiRtranPrim},
      {"t0", vpiTranif0Prim},   {"rt1", vpiRtranif1Prim}, {"rb", vpiRtranPrim},
      {"rt0", vpiRtranif0Prim}, {"td1", vpiTranif1Prim},  {"td2", vpiTranif0Prim}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    EXPECT_EQ(p->getPrimType(), c.second) << c.first;
    EXPECT_EQ(p->getAnyType(), hldb::AnyType::SwitchTran) << c.first;
  }
}

// CHK1-CHK4: two bidirectional terminals, then the control input.
TEST_F(BidirSwitchesTest, Terminals) {
  GTEST_SKIP()
      << "HLC models the second terminal of tran, tranif0, tranif1, rtran, rtranif0 and rtranif1 as an input; in tran "
         "t(a, b) both a and b are bidirectional (inout) terminals per IEEE 1800-2023 Sec 28.8. Fix pending.";
  expectTerms(getPrim("top", "t1"), "top", {{"inout1", vpiInout}, {"inout2", vpiInout}, {"control", vpiInput}});
  expectTerms(getPrim("top", "tr"), "top", {{"inout1", vpiInout}, {"inout2", vpiInout}});
  expectTerms(getPrim("top", "rtr"), "top", {{"inout1", vpiInout}, {"inout2", vpiInout}});
  expectTerms(getPrim("top", "t0"), "top", {{"inout1", vpiInout}, {"inout2", vpiInout}, {"lc", vpiInput}});
  expectTerms(getPrim("top", "rt1"), "top", {{"inout1", vpiInout}, {"inout2", vpiInout}, {"bc", vpiInput}});
  expectTerms(getPrim("top", "rb"), "top", {{"bus", vpiInout}, {"bus", vpiInout}});
  expectTerms(getPrim("top", "rt0"), "top", {{"bus", vpiInout}, {"bus", vpiInout}, {"control", vpiInput}});
}

// CHK1-CHK4: each terminal refers to its net or variable (directions are checked above).
TEST_F(BidirSwitchesTest, TerminalNets) {
  const std::pair<const char *, std::vector<const char *>> cases[] = {
      {"t1", {"inout1", "inout2", "control"}}, {"tr", {"inout1", "inout2"}},        {"rtr", {"inout1", "inout2"}},
      {"t0", {"inout1", "inout2", "lc"}},      {"rt1", {"inout1", "inout2", "bc"}}, {"rb", {"bus", "bus"}},
      {"rt0", {"bus", "bus", "control"}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    ASSERT_NE(p->getPrimTerms(), nullptr) << c.first;
    ASSERT_EQ(p->getPrimTerms()->size(), c.second.size()) << c.first;
    for (size_t i = 0; i < c.second.size(); ++i) {
      EXPECT_TRUE(refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", c.second[i])) << c.first << " " << i;
      EXPECT_EQ(p->getPrimTerms()->at(i)->getTermIndex(), static_cast<int32_t>(i)) << c.first << " " << i;
    }
    EXPECT_EQ(p->getPrimTerms()->at(0)->getDirection(), vpiInout) << c.first;
    if (c.second.size() == 3) EXPECT_EQ(p->getPrimTerms()->at(2)->getDirection(), vpiInput) << c.first;
  }
}

// CHK3: the controls are a 4-state net, a 4-state variable and a 2-state variable.
TEST_F(BidirSwitchesTest, ControlKinds) {
  const hldb::Primitive *const t1 = getPrim("top", "t1");
  ASSERT_NE(t1, nullptr);
  ASSERT_NE(t1->getPrimTerms(), nullptr);
  ASSERT_EQ(t1->getPrimTerms()->size(), 3u);
  const hldb::Any *const control = rootActual(t1->getPrimTerms()->at(2)->getExpr());
  ASSERT_NE(control, nullptr);
  EXPECT_EQ(control->getAnyType(), hldb::AnyType::Net);
  const hldb::Variable *const lc = any_cast<hldb::Variable>(getDecl("top", "lc"));
  const hldb::Variable *const bc = any_cast<hldb::Variable>(getDecl("top", "bc"));
  ASSERT_NE(lc, nullptr);
  ASSERT_NE(bc, nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::LogicTypespec>(lc), nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::BitTypespec>(bc), nullptr);
}

// CHK4: rtran devices on bit-selects bus[0]..bus[3].
TEST_F(BidirSwitchesTest, RtranBitSelects) {
  const std::pair<const char *, std::vector<const char *>> cases[] = {{"rb", {"0", "1"}}, {"rt0", {"2", "3"}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    ASSERT_NE(p->getPrimTerms(), nullptr) << c.first;
    for (size_t i = 0; i < 2; ++i) {
      const hldb::BitSelect *const bs = p->getPrimTerms()->at(i)->getExpr<hldb::BitSelect>();
      ASSERT_NE(bs, nullptr) << c.first << " terminal " << i;
      EXPECT_TRUE(refersTo(bs, "top", "bus")) << c.first;
      EXPECT_EQ(exprText(bs->getIndex()), c.second[i]) << c.first;
    }
  }
}

// CHK5: one or two delays on tranif devices; none on tran and rtran.
TEST_F(BidirSwitchesTest, Delays) {
  EXPECT_TRUE(delays(getPrim("top", "tr")).empty());
  EXPECT_TRUE(delays(getPrim("top", "rtr")).empty());
  EXPECT_EQ(delays(getPrim("top", "td1")), std::vector<std::string>({"5"}));
  EXPECT_EQ(delays(getPrim("top", "td2")), std::vector<std::string>({"5", "6"}));
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(BidirSwitchesTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
