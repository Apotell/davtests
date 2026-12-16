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

// IEEE 1800-2023 Sec 28.3.1: a gate or switch instance declaration begins with a keyword of Table
//   28-1
// (n_input gates, n_output gates, three-state gates, pull gates, MOS switches, bidirectional
// switches). A.1.4: gate_instantiation is a module_or_generate_item, so such a declaration can also
//   be
// written inside a generate block. Checked: the if-generate block g_if holds an xor and a not gate,
// the loop-generate block g_for a bufif1 and a pullup, and the case-generate block g_case a cmos
//   and an
// rtranif0 switch, each with its type and its terminal nets.
// Source: tests/Google/chapter-28/28.3.1--gate_in_generate.sv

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

#include <hldb/case_item.h>
#include <hldb/gen_block.h>
#include <hldb/gen_case.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class GateInGenerateTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3.1--gate_in_generate.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "28.3.1--gate_in_generate.sv") &&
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

// The generate construct of module top at position 'index', cast to 'T'.
template <typename T>
static const T *genStmt(size_t index) {
  const hldb::Module *const m = GateInGenerateTest::getModule("top");
  if ((m == nullptr) || (m->getGenStmts() == nullptr) || (m->getGenStmts()->size() <= index)) return nullptr;
  return any_cast<T>(m->getGenStmts()->at(index));
}

// The gate or switch 'name' among the items of generate block 'block'.
static const hldb::Primitive *blockPrim(const hldb::GenBlock *block, std::string_view name) {
  if ((block == nullptr) || (block->getStmts() == nullptr)) return nullptr;
  for (const hldb::Any *const item : *block->getStmts()) {
    const hldb::Primitive *const p = any_cast<hldb::Primitive>(item);
    if ((p != nullptr) && (p->getName() == name)) return p;
  }
  return nullptr;
}

static const hldb::GenBlock *ifBlock() {
  const hldb::GenIf *const g = genStmt<hldb::GenIf>(0);
  return (g == nullptr) ? nullptr : any_cast<hldb::GenBlock>(g->getStmt());
}

static const hldb::GenBlock *forBlock() {
  const hldb::GenFor *const g = genStmt<hldb::GenFor>(1);
  return (g == nullptr) ? nullptr : any_cast<hldb::GenBlock>(g->getStmt());
}

static const hldb::GenBlock *caseBlock() {
  const hldb::GenCase *const g = genStmt<hldb::GenCase>(2);
  if ((g == nullptr) || (g->getCaseItems() == nullptr) || (g->getCaseItems()->size() != 1)) return nullptr;
  return any_cast<hldb::GenBlock>(g->getCaseItems()->front()->getStmt());
}

// The terminals of 'p' refer to the nets 'nets' of top, in order (selects stripped).
static void expectNets(const hldb::Primitive *p, const std::vector<const char *> &nets) {
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getPrimTerms(), nullptr) << p->getName();
  ASSERT_EQ(p->getPrimTerms()->size(), nets.size()) << p->getName();
  for (size_t i = 0; i < nets.size(); ++i) {
    EXPECT_TRUE(GateInGenerateTest::refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", nets[i]))
        << p->getName() << " " << i;
  }
}

// The three generate constructs and their named blocks; the module itself has no primitive.
TEST_F(GateInGenerateTest, GenerateBlocks) {
  expectModuleSpan("top", 28, 48);
  const hldb::Module *const m = getModule("top");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getGenStmts(), nullptr);
  EXPECT_EQ(m->getGenStmts()->size(), 3u);
  EXPECT_TRUE((m->getPrimitives() == nullptr) || m->getPrimitives()->empty());
  ASSERT_NE(ifBlock(), nullptr);
  ASSERT_NE(forBlock(), nullptr);
  ASSERT_NE(caseBlock(), nullptr);
  EXPECT_EQ(ifBlock()->getName(), std::string_view("g_if"));
  EXPECT_EQ(forBlock()->getName(), std::string_view("g_for"));
  EXPECT_EQ(caseBlock()->getName(), std::string_view("g_case"));
}

// CHK1: the n_input gate xor and the n_output gate not in the if-generate block.
TEST_F(GateInGenerateTest, GatesInIfGenerate) {
  const hldb::Primitive *const gx = blockPrim(ifBlock(), "gx");
  const hldb::Primitive *const gn = blockPrim(ifBlock(), "gn");
  ASSERT_NE(gx, nullptr);
  ASSERT_NE(gn, nullptr);
  EXPECT_EQ(gx->getPrimType(), vpiXorPrim);
  EXPECT_EQ(gn->getPrimType(), vpiNotPrim);
  expectTerms(gx, "top", {{"o", vpiOutput}, {"a", vpiInput}, {"b", vpiInput}});
  expectTerms(gn, "top", {{"o", vpiOutput}, {"a", vpiInput}});
}

// CHK2: the three-state gate bufif1 and the pull gate pullup in the loop-generate block.
TEST_F(GateInGenerateTest, GatesInLoopGenerate) {
  const hldb::Primitive *const gb = blockPrim(forBlock(), "gb");
  const hldb::Primitive *const gp = blockPrim(forBlock(), "gp");
  ASSERT_NE(gb, nullptr);
  ASSERT_NE(gp, nullptr);
  EXPECT_EQ(gb->getPrimType(), vpiBufif1Prim);
  EXPECT_EQ(gp->getPrimType(), vpiPullupPrim);
  expectTerms(gb, "top", {{"o", vpiOutput}, {"a", vpiInput}, {"en", vpiInput}});
  expectTerms(gp, "top", {{"p", vpiOutput}});
}

// CHK3: the MOS switch cmos and the bidirectional switch rtranif0 in the case-generate block.
TEST_F(GateInGenerateTest, SwitchesInCaseGenerate) {
  const hldb::Primitive *const gc = blockPrim(caseBlock(), "gc");
  const hldb::Primitive *const gt = blockPrim(caseBlock(), "gt");
  ASSERT_NE(gc, nullptr);
  ASSERT_NE(gt, nullptr);
  EXPECT_EQ(gc->getPrimType(), vpiCmosPrim);
  EXPECT_EQ(gt->getPrimType(), vpiRtranif0Prim);
  expectTerms(gc, "top", {{"io1", vpiOutput}, {"a", vpiInput}, {"nc", vpiInput}, {"pc", vpiInput}});
  expectNets(gt, {"io1", "io2", "en"});
}

// The nets declared in top: o, a and b are [N-1:0] vectors, the others scalars.
TEST_F(GateInGenerateTest, Nets) {
  for (const char *const name : {"o", "a", "b"}) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", name));
    ASSERT_NE(n, nullptr) << name;
    EXPECT_EQ(n->getNetType(), vpiWire) << name;
    const hldb::Typespec *const ts = (n->getTypespec() == nullptr) ? nullptr : n->getTypespec()->getActual();
    const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(lt, nullptr) << name;
    ASSERT_NE(lt->getRanges(), nullptr) << name;
    ASSERT_EQ(lt->getRanges()->size(), 1u) << name;
    const hldb::Operation *const left = any_cast<hldb::Operation>(lt->getRanges()->front()->getLeftExpr());
    ASSERT_NE(left, nullptr) << name;
    EXPECT_EQ(left->getOpType(), vpiSubOp) << name;
    ASSERT_NE(left->getOperands(), nullptr) << name;
    ASSERT_EQ(left->getOperands()->size(), 2u) << name;
    EXPECT_EQ(exprText(left->getOperands()->at(0)), "N") << name;
    EXPECT_EQ(exprText(left->getOperands()->at(1)), "1") << name;
    EXPECT_EQ(exprText(lt->getRanges()->front()->getRightExpr()), "0") << name;
  }
  for (const char *const name : {"en", "nc", "pc", "io1", "io2", "p"}) expectNet("top", name, vpiWire);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(GateInGenerateTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
