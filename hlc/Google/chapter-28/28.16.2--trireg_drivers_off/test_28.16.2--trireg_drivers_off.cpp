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

// IEEE 1800-2023 Sec 28.16.2: "When the drivers of a trireg net make transitions from the 1, 0, or
// x logic states to off, the trireg net shall retain the previous 1, 0, or x logic state that was
// on its drivers. The z value shall not propagate from the drivers of a trireg net to a trireg net.
// A trireg net can only hold a z logic state when z is the initial logic state of the trireg net or
// when the trireg net is forced to the z state with a force statement (see 10.6.2)." Checked: a
// trireg driven by a bufif0 whose control turns it off, a small trireg driven by a continuous
// assignment that turns to 1'bz, and an undriven trireg (which keeps its initial z): the charge
// strengths, the delays, the drivers and the stimulus, as written.
// Source: tests/Google/chapter-28/28.16.2--trireg_drivers_off.sv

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

#include <hldb/force.h>
#include <hldb/null_stmt.h>
#include <hldb/release.h>
#include <hldb/table_entry.h>
#include <hldb/udp.h>
#include <hldb/udp_defn.h>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class TriregDriversOffTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.16.2--trireg_drivers_off.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.16.2--trireg_drivers_off.sv") &&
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

// The continuous assignments of module 'mod' that drive 'lhs', in source order.
static std::vector<const hldb::ContAssign *> driversOf(std::string_view mod, std::string_view lhs) {
  std::vector<const hldb::ContAssign *> result;
  const hldb::Module *const m = TriregDriversOffTest::getModule(mod);
  const hldb::Any *const decl = TriregDriversOffTest::getDecl(mod, lhs);
  if ((m == nullptr) || (decl == nullptr) || (m->getContAssigns() == nullptr)) return result;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (TriregDriversOffTest::rootActual(ca->getLhs()) == decl) result.emplace_back(ca);
  }
  return result;
}

// 'p' is a primitive of type 'type' with strength0 's0' and strength1 's1'.
static ::testing::AssertionResult isPrim(const hldb::Primitive *p, int32_t type, int32_t s0, int32_t s1) {
  if (p == nullptr) return ::testing::AssertionFailure() << "no primitive";
  if (p->getPrimType() != type) return ::testing::AssertionFailure() << "type " << p->getPrimType();
  if (p->getStrength0() != s0) return ::testing::AssertionFailure() << "strength0 " << p->getStrength0();
  if (p->getStrength1() != s1) return ::testing::AssertionFailure() << "strength1 " << p->getStrength1();
  return ::testing::AssertionSuccess();
}

// 'ca' has strength0 's0', strength1 's1' and the right-hand side text 'rhs'.
static ::testing::AssertionResult isAssign(const hldb::ContAssign *ca, int32_t s0, int32_t s1, std::string_view rhs) {
  if (ca == nullptr) return ::testing::AssertionFailure() << "no assignment";
  if (ca->getStrength0() != s0) return ::testing::AssertionFailure() << "strength0 " << ca->getStrength0();
  if (ca->getStrength1() != s1) return ::testing::AssertionFailure() << "strength1 " << ca->getStrength1();
  const std::string text = TriregDriversOffTest::exprText(ca->getRhs());
  if (text != rhs) return ::testing::AssertionFailure() << "rhs " << text;
  return ::testing::AssertionSuccess();
}

// 'strength' is unspecified (0) or the default 'def' given by the LRM.
static bool isDefault(int32_t strength, int32_t def) { return (strength == 0) || (strength == def); }

// The initial value of variable 'name' of module 'mod' as text, or "" when it has none.
static std::string initOf(std::string_view mod, std::string_view name) {
  const hldb::Variable *const v = any_cast<hldb::Variable>(TriregDriversOffTest::getDecl(mod, name));
  return ((v == nullptr) || (v->getExpr() == nullptr)) ? std::string() : TriregDriversOffTest::exprText(v->getExpr());
}

// The terminals of 'p' refer, in order, to the declarations 'names' of module top (directions are not
// checked here).
static ::testing::AssertionResult termsAre(const hldb::Primitive *p, const std::vector<std::string_view> &names) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr)) return ::testing::AssertionFailure() << "no terminals";
  if (p->getPrimTerms()->size() != names.size()) {
    return ::testing::AssertionFailure() << p->getPrimTerms()->size() << " terminals";
  }
  for (size_t i = 0; i < names.size(); ++i) {
    if (!TriregDriversOffTest::refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", names[i])) {
      return ::testing::AssertionFailure() << "terminal " << i << " is not " << names[i];
    }
  }
  return ::testing::AssertionSuccess();
}

// 'p' is a switch of type 'type' with no delay and no strength of its own.
static ::testing::AssertionResult isSwitch(const hldb::Primitive *p, int32_t type) {
  if (p == nullptr) return ::testing::AssertionFailure() << "no primitive";
  if (p->getPrimType() != type) return ::testing::AssertionFailure() << "type " << p->getPrimType();
  if ((p->getDelays() != nullptr) && !p->getDelays()->empty()) return ::testing::AssertionFailure() << "has delays";
  if ((p->getStrength0() != 0) || (p->getStrength1() != 0)) return ::testing::AssertionFailure() << "has a strength";
  return ::testing::AssertionSuccess();
}

// The charge strength of the trireg net 'name' of module top, or -1.
static int32_t chargeOf(std::string_view name) {
  const hldb::Net *const n = any_cast<hldb::Net>(TriregDriversOffTest::getDecl("top", name));
  return (n == nullptr) ? -1 : n->getChargeStrength();
}

// The net 'name' of module top, or nullptr.
static const hldb::Net *netOf(std::string_view name) {
  return any_cast<hldb::Net>(TriregDriversOffTest::getDecl("top", name));
}

// The values of the net delay of the net 'name' of module top, as text (empty: no net delay).
static std::vector<std::string> netDelay(std::string_view name) {
  const hldb::Net *const n = netOf(name);
  return (n == nullptr) ? std::vector<std::string>({"no net"}) : TriregDriversOffTest::delayList(n->getDelay());
}

// The value expressions of a net, assignment or gate delay, in order.
static std::vector<const hldb::Any *> delayItems(const hldb::Any *expr) {
  std::vector<const hldb::Any *> result;
  if (expr == nullptr) return result;
  if (const hldb::DelayTerm *const dt = any_cast<hldb::DelayTerm>(expr)) {
    if (dt->getValues() != nullptr) {
      for (const hldb::Any *const v : *dt->getValues()) result.emplace_back(v);
    }
    return result;
  }
  if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
    if ((op->getOpType() == vpiListOp) && (op->getOperands() != nullptr)) {
      for (const hldb::Any *const o : *op->getOperands()) result.emplace_back(o);
      return result;
    }
  }
  result.emplace_back(expr);
  return result;
}

// Text of 'expr': a constant or a reference as written, otherwise "op<type>" for an operation.
static std::string part(const hldb::Any *expr) {
  if (const hldb::Operation *const op = any_cast<hldb::Operation>(expr)) {
    if (op->getOpType() != vpiMinTypMaxOp) return "op" + std::to_string(op->getOpType());
  }
  return TriregDriversOffTest::exprText(expr);
}

// The three parts of the min:typ:max expression 'expr' (empty if it is not one).
static std::vector<std::string> mtm(const hldb::Any *expr) {
  std::vector<std::string> result;
  const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
  if ((op == nullptr) || (op->getOpType() != vpiMinTypMaxOp) || (op->getOperands() == nullptr)) return result;
  for (const hldb::Any *const o : *op->getOperands()) result.emplace_back(part(o));
  return result;
}

// "op<type>" for an operation of type 'type'.
static std::string op(int32_t type) { return "op" + std::to_string(type); }

// The statement 's' flattened to text: "#d" for a delay control (then its statement), "x=v" for an
// assignment, "force x=v", "release x", ";" for a null statement and "?" for anything else.
static void flatten(const hldb::Any *s, std::vector<std::string> &out) {
  if (s == nullptr) return;
  if (const hldb::Begin *const b = any_cast<hldb::Begin>(s)) {
    if (b->getStmts() != nullptr) {
      for (const hldb::Any *const x : *b->getStmts()) flatten(x, out);
    }
    return;
  }
  if (const hldb::DelayControl *const dc = any_cast<hldb::DelayControl>(s)) {
    out.emplace_back("#" + TriregDriversOffTest::exprText(dc->getDelay()));
    flatten(dc->getStmt(), out);
    return;
  }
  if (const hldb::Assignment *const a = any_cast<hldb::Assignment>(s)) {
    out.emplace_back(TriregDriversOffTest::exprText(a->getLhs()) + "=" + TriregDriversOffTest::exprText(a->getRhs()));
    return;
  }
  if (const hldb::Force *const f = any_cast<hldb::Force>(s)) {
    out.emplace_back("force " + TriregDriversOffTest::exprText(f->getLhs()) + "=" +
                     TriregDriversOffTest::exprText(f->getRhs()));
    return;
  }
  if (const hldb::Release *const r = any_cast<hldb::Release>(s)) {
    out.emplace_back("release " + TriregDriversOffTest::exprText(r->getLhs()));
    return;
  }
  out.emplace_back((s->getAnyType() == hldb::AnyType::NullStmt) ? ";" : "?");
}

// The statements of the 'index'th process of module top, flattened.
static std::vector<std::string> script(size_t index = 0) {
  std::vector<std::string> out;
  const hldb::Module *const m = TriregDriversOffTest::getModule("top");
  if ((m == nullptr) || (m->getProcesses() == nullptr) || (index >= m->getProcesses()->size())) return out;
  if (const hldb::Initial *const init = any_cast<hldb::Initial>(m->getProcesses()->at(index))) {
    flatten(init->getStmt(), out);
  }
  return out;
}

// CHK1: t1 has the default charge strength medium, the delays (3, 4, 40), and is driven by the bufif0 g.
TEST_F(TriregDriversOffTest, GateDriven) {
  expectNet("top", "t1", vpiTriReg);
  EXPECT_TRUE(isDefault(chargeOf("t1"), vpiMediumCharge)) << chargeOf("t1");
  EXPECT_EQ(netDelay("t1"), std::vector<std::string>({"3", "4", "40"}));
  const hldb::Primitive *const g = getPrim("top", "g");
  ASSERT_NE(g, nullptr);
  EXPECT_EQ(g->getPrimType(), vpiBufif0Prim);
  expectTerms(g, "top", {{"t1", vpiOutput}, {"d", vpiInput}, {"en", vpiInput}});
}

// CHK2: the small trireg t2 with the delays (1, 1, 15) is assigned en ? 1'bz : d.
TEST_F(TriregDriversOffTest, AssignDriven) {
  expectNet("top", "t2", vpiTriReg);
  EXPECT_EQ(chargeOf("t2"), vpiSmallCharge);
  EXPECT_EQ(netDelay("t2"), std::vector<std::string>({"1", "1", "15"}));
  const std::vector<const hldb::ContAssign *> c = driversOf("top", "t2");
  ASSERT_EQ(c.size(), 1u);
  const hldb::Operation *const o = any_cast<hldb::Operation>(c[0]->getRhs());
  ASSERT_NE(o, nullptr);
  EXPECT_EQ(o->getOpType(), vpiConditionOp);
  ASSERT_NE(o->getOperands(), nullptr);
  ASSERT_EQ(o->getOperands()->size(), 3u);
  EXPECT_TRUE(refersTo(o->getOperands()->at(0), "top", "en"));
  EXPECT_EQ(exprText(o->getOperands()->at(1)), "1'bz");
  EXPECT_TRUE(refersTo(o->getOperands()->at(2), "top", "d"));
}

// CHK3: the large trireg t3 has the delays (0, 0, 10), no continuous assignment and no declaration
// assignment.
TEST_F(TriregDriversOffTest, Undriven) {
  expectNet("top", "t3", vpiTriReg);
  EXPECT_EQ(chargeOf("t3"), vpiLargeCharge);
  EXPECT_EQ(netDelay("t3"), std::vector<std::string>({"0", "0", "10"}));
  EXPECT_TRUE(driversOf("top", "t3").empty());
  const hldb::Net *const n = netOf("t3");
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getValue(), nullptr);
}

// CHK4: en starts at 1'b0 and becomes 1'b1 after 10.
TEST_F(TriregDriversOffTest, Stimulus) {
  EXPECT_EQ(initOf("top", "d"), "1'b0");
  EXPECT_EQ(initOf("top", "en"), "1'b0");
  EXPECT_EQ(script(), std::vector<std::string>({"#10", "en=1'b1"}));
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(TriregDriversOffTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
