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

// IEEE 1800-2023 Sec 28.12: "Nets with user-defined nettypes shall not have strength levels.
// Combining signal values for nets with user-defined nettypes shall follow the rules in 6.6.7. Any
// strength associated with any drivers of a net with a user-defined nettype shall be ignored."
// A.6.1: continuous_assign ::= assign [ drive_strength ] [ delay3 ] list_of_net_assignments, so a
// strength on a driver of such a net is legal and only ignored. Sec 6.6.7: "A second form of a
// nettype declaration is to create another name for an existing nettype." Checked: two strength
// drivers of the rNet net n, two drivers (one with strength) of the aNet net an, the nettypes and
// their resolution function rsum, and a wire w whose driver keeps its strength for comparison.
// Source: tests/Google/chapter-28/28.12--udnt_assign_strength.sv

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

#include <hldb/typedef_typespec.h>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class UdntAssignStrengthTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.12--udnt_assign_strength.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.12--udnt_assign_strength.sv") &&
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

// The continuous assignments of module top that drive 'lhs', in source order.
static std::vector<const hldb::ContAssign *> driversOf(std::string_view lhs) {
  std::vector<const hldb::ContAssign *> result;
  const hldb::Module *const m = UdntAssignStrengthTest::getModule("top");
  const hldb::Any *const decl = UdntAssignStrengthTest::getDecl("top", lhs);
  if ((m == nullptr) || (decl == nullptr) || (m->getContAssigns() == nullptr)) return result;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (UdntAssignStrengthTest::rootActual(ca->getLhs()) == decl) result.emplace_back(ca);
  }
  return result;
}

// The user-defined nettype of net 'name' of module top, or nullptr.
static const hldb::Typedef *nettypeOf(std::string_view name) {
  return hldb::getNettype(any_cast<hldb::Net>(UdntAssignStrengthTest::getDecl("top", name)));
}

// The name of the resolution function of nettype 'nt', or "" when it has none.
static std::string_view resolutionName(const hldb::Typedef *nt) {
  if ((nt == nullptr) || (nt->getResolutionFunc() == nullptr)) return "";
  const hldb::Function *const f = nt->getResolutionFunc()->getActual<hldb::Function>();
  return (f == nullptr) ? std::string_view("?") : f->getName();
}

// CHK1: n has the nettype rNet resolved by rsum, and two drivers whose strengths are kept as written.
TEST_F(UdntAssignStrengthTest, RNetDrivers) {
  const hldb::Typedef *const nt = nettypeOf("n");
  ASSERT_NE(nt, nullptr);
  EXPECT_EQ(nt->getName(), std::string_view("rNet"));
  EXPECT_TRUE(nt->getIsNettype());
  EXPECT_EQ(resolutionName(nt), std::string_view("rsum"));
  const std::vector<const hldb::ContAssign *> d = driversOf("n");
  ASSERT_EQ(d.size(), 2u);
  EXPECT_EQ(d[0]->getStrength0(), vpiStrongDrive);
  EXPECT_EQ(d[0]->getStrength1(), vpiWeakDrive);
  EXPECT_TRUE(refersTo(d[0]->getRhs(), "top", "r1"));
  EXPECT_EQ(d[1]->getStrength0(), vpiPullDrive);
  EXPECT_EQ(d[1]->getStrength1(), vpiPullDrive);
  EXPECT_TRUE(refersTo(d[1]->getRhs(), "top", "r2"));
}

// CHK2: an has the alias nettype aNet, another name for rNet, and two drivers: (weak0, weak1), and no strength,
// which has the default (strong0, strong1) of Sec 10.3.4.
TEST_F(UdntAssignStrengthTest, AliasNetDrivers) {
  const hldb::Typedef *const nt = nettypeOf("an");
  ASSERT_NE(nt, nullptr);
  EXPECT_EQ(nt->getName(), std::string_view("aNet"));
  EXPECT_TRUE(nt->getIsNettype());
  ASSERT_NE(nt->getAlias(), nullptr);
  const hldb::TypedefTypespec *const target = any_cast<hldb::TypedefTypespec>(nt->getAlias()->getActual());
  ASSERT_NE(target, nullptr);
  ASSERT_NE(target->getTypedef(), nullptr);
  EXPECT_EQ(target->getTypedef()->getName(), std::string_view("rNet"));
  const std::vector<const hldb::ContAssign *> d = driversOf("an");
  ASSERT_EQ(d.size(), 2u);
  EXPECT_EQ(d[0]->getStrength0(), vpiWeakDrive);
  EXPECT_EQ(d[0]->getStrength1(), vpiWeakDrive);
  EXPECT_TRUE(refersTo(d[0]->getRhs(), "top", "r1"));
  EXPECT_EQ(d[1]->getStrength0(), vpiStrongDrive);
  EXPECT_EQ(d[1]->getStrength1(), vpiStrongDrive);
  EXPECT_TRUE(refersTo(d[1]->getRhs(), "top", "r2"));
}

// CHK3: the wire w is not of a user-defined nettype; its driver has (weak0, supply1).
TEST_F(UdntAssignStrengthTest, BuiltinWireDriver) {
  expectNet("top", "w", vpiWire);
  EXPECT_EQ(nettypeOf("w"), nullptr);
  const std::vector<const hldb::ContAssign *> d = driversOf("w");
  ASSERT_EQ(d.size(), 1u);
  EXPECT_EQ(d[0]->getStrength0(), vpiWeakDrive);
  EXPECT_EQ(d[0]->getStrength1(), vpiSupplyDrive);
}

// The real variables r1 and r2, and the resolution function rsum of rNet: automatic, returns real,
// one input argument drivers (Sec 6.6.7).
TEST_F(UdntAssignStrengthTest, VariablesAndResolutionFunction) {
  for (const char *const name : {"r1", "r2"}) {
    const hldb::Variable *const v = any_cast<hldb::Variable>(getDecl("top", name));
    ASSERT_NE(v, nullptr) << name;
    EXPECT_NE(hldb::getTypespec<hldb::RealTypespec>(v), nullptr) << name;
  }
  const hldb::Typedef *const nt = nettypeOf("n");
  ASSERT_NE(nt, nullptr);
  ASSERT_NE(nt->getResolutionFunc(), nullptr);
  const hldb::Function *const f = nt->getResolutionFunc()->getActual<hldb::Function>();
  ASSERT_NE(f, nullptr);
  EXPECT_TRUE(f->getAutomatic());
  EXPECT_NE(hldb::getTypespec<hldb::RealTypespec>(f->getReturn()), nullptr);
  ASSERT_NE(f->getIODecls(), nullptr);
  ASSERT_EQ(f->getIODecls()->size(), 1u);
  EXPECT_EQ(f->getIODecls()->front()->getName(), std::string_view("drivers"));
  const hldb::Begin *const body = f->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);
  const hldb::Assignment *const init = any_cast<hldb::Assignment>(body->getStmts()->at(0));
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(exprText(init->getRhs()), "0.0");
  const hldb::ForeachStmt *const loop = any_cast<hldb::ForeachStmt>(body->getStmts()->at(1));
  ASSERT_NE(loop, nullptr);
  ASSERT_NE(loop->getStmt(), nullptr);
  EXPECT_EQ(loop->getStmt()->getAnyType(), hldb::AnyType::Assignment);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(UdntAssignStrengthTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
