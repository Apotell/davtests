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

// IEEE 1800-2023 Sec 28.3.6 Examples 2-4. Example 2: driver declares bufif0 ar[3:0] (out, in, en),
// equivalent to four bufif0 ar3..ar0 on the bits out[3]..out[0]. Example 3: busdriver_equiv
//   connects
// an array of four driver instances to {bushigh, buslow}, busin and {enh, enh, enl, enl},
//   equivalent
// to the four busar3..busar0 of busdriver. Example 4: dffn creates DFF dff[bits-1:0] and
//   MxN_pipeline
// chains dffn #(M) p[1:N] ({out, t}, {t, in}, clk). In a definition model the connections are the
// expressions as written (each element gets its part-select only after elaboration). Checked: the
// gate array terminals bind to the vectors; the single bufifs bind to the bits with their indexes;
// the module array connections bind to the right ports and refer to the right nets; the parameter
// override #(M); in an elaborated model, the part-select each element of ar gets (the LSB goes to
//   the
// instance of the right-hand index).
// Source: tests/Google/chapter-28/28.3.6--gate_array_connections.sv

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

class GateArrayConnectionsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.6--gate_array_connections.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.3.6--gate_array_connections.sv") &&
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

// The connection of 'inst' that is bound to the port named 'port' of the instantiated module.
static const hldb::NamedArgument *argOf(const hldb::RefInstance *inst, std::string_view port) {
  if ((inst == nullptr) || (inst->getArguments() == nullptr)) return nullptr;
  for (const hldb::NamedArgument *const na : *inst->getArguments()) {
    if (const hldb::Port *const p = any_cast<hldb::Port>(hldb::getActual(na->getLowConn()))) {
      if (p->getName() == port) return na;
    }
  }
  return nullptr;
}

// Name of the port connection 'index' of 'inst' is bound to, or "".
static std::string_view portOf(const hldb::RefInstance *inst, size_t index) {
  if ((inst == nullptr) || (inst->getArguments() == nullptr) || (index >= inst->getArguments()->size())) return "";
  const hldb::Port *const p = any_cast<hldb::Port>(hldb::getActual(inst->getArguments()->at(index)->getLowConn()));
  return (p == nullptr) ? std::string_view("") : p->getName();
}

static const hldb::RefInstance *instOf(std::string_view mod, std::string_view name) {
  const hldb::Module *const m =
      hldb::findByDefName<hldb::Module>(mod, GateArrayConnectionsTest::design()->getAllModules());
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
}

// The operands of a concatenation, as the declarations they refer to.
static std::vector<const hldb::Any *> concatActuals(const hldb::Any *expr) {
  std::vector<const hldb::Any *> result;
  const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
  if ((op == nullptr) || (op->getOpType() != vpiConcatOp) || (op->getOperands() == nullptr)) return result;
  for (const hldb::Any *const o : *op->getOperands()) {
    const hldb::RefObj *const r = any_cast<hldb::RefObj>(o);
    result.emplace_back((r == nullptr) ? nullptr : r->getActual());
  }
  return result;
}

// CHK1: bufif0 ar[3:0] is a gate array whose terminals are the vectors out, in and en.
TEST_F(GateArrayConnectionsTest, DriverArray) {
  const hldb::PrimitiveArray *const ar = getPrimArray("driver", "ar");
  ASSERT_NE(ar, nullptr);
  ASSERT_NE(ar->getRanges(), nullptr);
  ASSERT_EQ(ar->getRanges()->size(), 1u);
  EXPECT_EQ(exprText(ar->getRanges()->front()->getLeftExpr()), "3");
  EXPECT_EQ(exprText(ar->getRanges()->front()->getRightExpr()), "0");
  const hldb::Primitive *const elem = arrayElem(ar);
  ASSERT_NE(elem, nullptr);
  EXPECT_EQ(elem->getPrimType(), vpiBufif0Prim);
  expectTerms(elem, "driver", {{"out", vpiOutput}, {"in", vpiInput}, {"en", vpiInput}});
}

// CHK2: each separate bufif0 connects bit k of out and in, and en.
TEST_F(GateArrayConnectionsTest, DriverEquivBits) {
  const char *const names[] = {"ar3", "ar2", "ar1", "ar0"};
  for (int32_t k = 0; k < 4; ++k) {
    const hldb::Primitive *const p = getPrim("driver_equiv", names[k]);
    ASSERT_NE(p, nullptr) << names[k];
    EXPECT_EQ(p->getPrimType(), vpiBufif0Prim) << names[k];
    expectTerms(p, "driver_equiv", {{"out", vpiOutput}, {"in", vpiInput}, {"en", vpiInput}});
    for (size_t t = 0; t < 2; ++t) {
      const hldb::BitSelect *const bs = p->getPrimTerms()->at(t)->getExpr<hldb::BitSelect>();
      ASSERT_NE(bs, nullptr) << names[k] << " terminal " << t;
      EXPECT_EQ(exprText(bs->getIndex()), std::to_string(3 - k)) << names[k] << " terminal " << t;
    }
  }
}

// CHK3: the four driver instances get the part-selects as written, positionally on (in, out, en).
TEST_F(GateArrayConnectionsTest, BusdriverPartSelects) {
  const char *const names[] = {"busar3", "busar2", "busar1", "busar0"};
  const char *const outs[] = {"bushigh", "bushigh", "buslow", "buslow"};
  const char *const ens[] = {"enh", "enh", "enl", "enl"};
  const char *const inBounds[][2] = {{"15", "12"}, {"11", "8"}, {"7", "4"}, {"3", "0"}};
  const char *const outBounds[][2] = {{"7", "4"}, {"3", "0"}, {"7", "4"}, {"3", "0"}};
  for (size_t k = 0; k < 4; ++k) {
    const hldb::RefInstance *const inst = instOf("busdriver", names[k]);
    ASSERT_NE(inst, nullptr) << names[k];
    ASSERT_NE(inst->getArguments(), nullptr) << names[k];
    ASSERT_EQ(inst->getArguments()->size(), 3u) << names[k];
    const hldb::PartSelect *const in = inst->getArguments()->at(0)->getHighConn<hldb::PartSelect>();
    const hldb::PartSelect *const out = inst->getArguments()->at(1)->getHighConn<hldb::PartSelect>();
    ASSERT_NE(in, nullptr) << names[k];
    ASSERT_NE(out, nullptr) << names[k];
    EXPECT_TRUE(refersTo(in, "busdriver", "busin")) << names[k];
    EXPECT_TRUE(refersTo(out, "busdriver", outs[k])) << names[k];
    ASSERT_NE(in->getRange(), nullptr);
    ASSERT_NE(out->getRange(), nullptr);
    EXPECT_EQ(exprText(in->getRange()->getLeftExpr()), inBounds[k][0]) << names[k];
    EXPECT_EQ(exprText(in->getRange()->getRightExpr()), inBounds[k][1]) << names[k];
    EXPECT_EQ(exprText(out->getRange()->getLeftExpr()), outBounds[k][0]) << names[k];
    EXPECT_EQ(exprText(out->getRange()->getRightExpr()), outBounds[k][1]) << names[k];
    EXPECT_TRUE(refersTo(inst->getArguments()->at(2)->getHighConn(), "busdriver", ens[k])) << names[k];
    // Ordered connections bind to driver's ports by position: (in, out, en).
    EXPECT_EQ(portOf(inst, 0), std::string_view("in")) << names[k];
    EXPECT_EQ(portOf(inst, 1), std::string_view("out")) << names[k];
    EXPECT_EQ(portOf(inst, 2), std::string_view("en")) << names[k];
  }
}

// CHK4: the array busar[3:0] of driver instances.
TEST_F(GateArrayConnectionsTest, BusdriverEquivArray) {
  const hldb::RefInstance *const busar = instOf("busdriver_equiv", "busar");
  ASSERT_NE(busar, nullptr);
  ASSERT_NE(busar->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const array = busar->getTypespec()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(array, nullptr) << "busar is not an instance array";
  ASSERT_NE(array->getRange(), nullptr);
  EXPECT_EQ(exprText(array->getRange()->getLeftExpr()), "3");
  EXPECT_EQ(exprText(array->getRange()->getRightExpr()), "0");
  ASSERT_NE(array->getElemTypespec(), nullptr);
  const hldb::ModuleTypespec *const elem = array->getElemTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(elem, nullptr);
  EXPECT_EQ(elem->getDefName(), std::string_view("driver"));
}

// CHK4: .out({bushigh, buslow}), .in(busin), .en({enh, enh, enl, enl}) bind to driver's ports.
TEST_F(GateArrayConnectionsTest, BusdriverEquivConnections) {
  const hldb::RefInstance *const busar = instOf("busdriver_equiv", "busar");
  ASSERT_NE(busar, nullptr);
  ASSERT_NE(busar->getArguments(), nullptr);
  ASSERT_EQ(busar->getArguments()->size(), 3u);
  const char *const order[] = {"out", "in", "en"};
  for (size_t i = 0; i < 3; ++i) {
    EXPECT_TRUE(busar->getArguments()->at(i)->getConnByName()) << i;
    EXPECT_EQ(portOf(busar, i), std::string_view(order[i])) << i;
  }
  const hldb::NamedArgument *const out = argOf(busar, "out");
  const hldb::NamedArgument *const in = argOf(busar, "in");
  const hldb::NamedArgument *const en = argOf(busar, "en");
  ASSERT_NE(out, nullptr);
  ASSERT_NE(in, nullptr);
  ASSERT_NE(en, nullptr);
  const hldb::Any *const bushigh = getDecl("busdriver_equiv", "bushigh");
  const hldb::Any *const buslow = getDecl("busdriver_equiv", "buslow");
  const hldb::Any *const enh = getDecl("busdriver_equiv", "enh");
  const hldb::Any *const enl = getDecl("busdriver_equiv", "enl");
  ASSERT_NE(bushigh, nullptr);
  ASSERT_NE(buslow, nullptr);
  ASSERT_NE(enh, nullptr);
  ASSERT_NE(enl, nullptr);
  EXPECT_EQ(concatActuals(out->getHighConn()), std::vector<const hldb::Any *>({bushigh, buslow}));
  EXPECT_TRUE(refersTo(in->getHighConn(), "busdriver_equiv", "busin"));
  EXPECT_EQ(concatActuals(en->getHighConn()), std::vector<const hldb::Any *>({enh, enh, enl, enl}));
}

// CHK5: DFF dff[bits-1:0] (q, d, clk): an array of DFF whose range uses the parameter bits.
TEST_F(GateArrayConnectionsTest, DffnRow) {
  const hldb::RefInstance *const dff = instOf("dffn", "dff");
  ASSERT_NE(dff, nullptr);
  ASSERT_NE(dff->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const array = dff->getTypespec()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(array, nullptr) << "dff is not an instance array";
  ASSERT_NE(array->getRange(), nullptr);
  const hldb::Operation *const left = array->getRange()->getLeftExpr<hldb::Operation>();
  ASSERT_NE(left, nullptr) << "left bound is bits-1";
  EXPECT_EQ(left->getOpType(), vpiSubOp);
  EXPECT_EQ(exprText(array->getRange()->getRightExpr()), "0");
  ASSERT_NE(dff->getArguments(), nullptr);
  ASSERT_EQ(dff->getArguments()->size(), 3u);
  const char *const nets[] = {"q", "d", "clk"};
  for (size_t i = 0; i < 3; ++i) {
    EXPECT_TRUE(refersTo(dff->getArguments()->at(i)->getHighConn(), "dffn", nets[i])) << nets[i];
  }
}

// CHK5: dffn #(M) p[1:N] ({out, t}, {t, in}, clk): an array of dffn with bits overridden by M.
TEST_F(GateArrayConnectionsTest, PipelineColumns) {
  const hldb::RefInstance *const p = instOf("MxN_pipeline", "p");
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const array = p->getTypespec()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(array, nullptr) << "p is not an instance array";
  ASSERT_NE(array->getRange(), nullptr);
  EXPECT_EQ(exprText(array->getRange()->getLeftExpr()), "1");
  EXPECT_EQ(exprText(array->getRange()->getRightExpr()), "N");
  ASSERT_NE(array->getElemTypespec(), nullptr);
  const hldb::ModuleTypespec *const elem = array->getElemTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(elem, nullptr);
  EXPECT_EQ(elem->getDefName(), std::string_view("dffn"));
  ASSERT_NE(p->getArguments(), nullptr);
  ASSERT_EQ(p->getArguments()->size(), 3u);
  const hldb::Any *const out = getDecl("MxN_pipeline", "out");
  const hldb::Any *const t = getDecl("MxN_pipeline", "t");
  const hldb::Any *const in = getDecl("MxN_pipeline", "in");
  ASSERT_NE(out, nullptr);
  ASSERT_NE(t, nullptr);
  ASSERT_NE(in, nullptr);
  EXPECT_EQ(concatActuals(p->getArguments()->at(0)->getHighConn()), std::vector<const hldb::Any *>({out, t}));
  EXPECT_EQ(concatActuals(p->getArguments()->at(1)->getHighConn()), std::vector<const hldb::Any *>({t, in}));
  EXPECT_TRUE(refersTo(p->getArguments()->at(2)->getHighConn(), "MxN_pipeline", "clk"));
}

// CHK5: wire [M*(N-1):1] t: the net that chains the columns, with the range M*(N-1) down to 1.
TEST_F(GateArrayConnectionsTest, PipelineNetT) {
  const hldb::Net *const t = any_cast<hldb::Net>(getDecl("MxN_pipeline", "t"));
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getNetType(), vpiWire);
  ASSERT_NE(t->getTypespec(), nullptr);
  const hldb::LogicTypespec *const lt = t->getTypespec()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(lt, nullptr);
  ASSERT_NE(lt->getRanges(), nullptr);
  ASSERT_EQ(lt->getRanges()->size(), 1u);
  const hldb::Operation *const left = lt->getRanges()->front()->getLeftExpr<hldb::Operation>();
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(left->getOpType(), vpiMultOp);
  EXPECT_EQ(exprText(lt->getRanges()->front()->getRightExpr()), "1");
}

// CHK5: #(M) overrides dffn's first parameter, bits, with M.
TEST_F(GateArrayConnectionsTest, PipelineParamOverride) {
  const hldb::RefInstance *const p = instOf("MxN_pipeline", "p");
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const array = p->getTypespec()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(array, nullptr);
  ASSERT_NE(array->getElemTypespec(), nullptr);
  const hldb::ModuleTypespec *const elem = array->getElemTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(elem, nullptr);
  ASSERT_NE(elem->getParamAssigns(), nullptr);
  ASSERT_EQ(elem->getParamAssigns()->size(), 1u);
  const hldb::ParamAssign *const pa = elem->getParamAssigns()->front();
  const hldb::Any *const lhs = pa->getLhs();
  ASSERT_NE(lhs, nullptr);
  // The definition the elements refer to: dffn, with its own parameter bits.
  const hldb::Module *const dffn = elem->getModule();
  ASSERT_NE(dffn, nullptr);
  EXPECT_EQ(dffn->getDefName(), std::string_view("dffn"));
  const hldb::Parameter *const bits = hldb::findByName<hldb::Parameter>("bits", dffn->getParameters());
  ASSERT_NE(bits, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(lhs), bits);
  const hldb::RefObj *const rhs = pa->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr);
  const hldb::Module *const pipe = getModule("MxN_pipeline");
  ASSERT_NE(pipe, nullptr);
  const hldb::Parameter *const m = hldb::findByName<hldb::Parameter>("M", pipe->getParameters());
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(rhs->getActual(), m);
}

// CHK1: element k of ar gets out[k], in[k]; the LSB goes to the right-hand index (elaborated only).
TEST_F(GateArrayConnectionsTest, DriverArrayElementsGetBits) {
  if (!m_design->getElaborated()) GTEST_SKIP() << kNotElaborated;
  const hldb::PrimitiveArray *const ar = getPrimArray("driver", "ar");
  ASSERT_NE(ar, nullptr);
  ASSERT_NE(ar->getPrimitives(), nullptr);
  ASSERT_EQ(ar->getPrimitives()->size(), 4u);
  for (const hldb::Primitive *const p : *ar->getPrimitives()) {
    ASSERT_NE(p->getPrimTerms(), nullptr);
    const hldb::BitSelect *const bs = p->getPrimTerms()->front()->getExpr<hldb::BitSelect>();
    ASSERT_NE(bs, nullptr);
    EXPECT_EQ(exprText(bs->getIndex()), exprText(p->getIndex()));
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(GateArrayConnectionsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
