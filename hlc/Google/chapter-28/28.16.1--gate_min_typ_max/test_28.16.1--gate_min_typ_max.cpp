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

// IEEE 1800-2023 Sec 28.16.1: delays on gate primitives allow min:typ:max values for each of the
// rise, fall and turn-off delays, as expressions separated by colons, with no required relation
// between them. LRM example iobuf: bufif0 #(5:7:9, 8:10:12, 15:18:21) b1 (io1, io2, dir);
// bufif1 #(6:8:10, 5:7:9, 13:17:19) b2 (io2, io1, dir);. Procedural delay controls also allow them:
// #(95:100:105) clk = 1; #(min_hi:typ_hi:max_hi) clk = 0;. Checked: each gate delay is a
//   min:typ:max
// operation with three values; the procedural delays are min:typ:max operations, the second
//   referring
// to the parameters.
// Source: tests/Google/chapter-28/28.16.1--gate_min_typ_max.sv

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

class GateMinTypMaxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.16.1--gate_min_typ_max.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Design *design() { return m_design; }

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

// CHK1/CHK3: each delay of b1, b2 and n is a min:typ:max operation.
TEST_F(GateMinTypMaxTest, GateDelays) {
  EXPECT_EQ(delays(getPrim("iobuf", "b1")), std::vector<std::string>({"5:7:9", "8:10:12", "15:18:21"}));
  EXPECT_EQ(delays(getPrim("iobuf", "b2")), std::vector<std::string>({"6:8:10", "5:7:9", "13:17:19"}));
  EXPECT_EQ(delays(getPrim("unordered", "n")), std::vector<std::string>({"9:5:1"}));
}

// CHK1: the gates of iobuf keep their types and terminals.
TEST_F(GateMinTypMaxTest, IobufTerminals) {
  const hldb::Primitive *const b1 = getPrim("iobuf", "b1");
  const hldb::Primitive *const b2 = getPrim("iobuf", "b2");
  ASSERT_NE(b1, nullptr);
  ASSERT_NE(b2, nullptr);
  EXPECT_EQ(b1->getPrimType(), vpiBufif0Prim);
  EXPECT_EQ(b2->getPrimType(), vpiBufif1Prim);
  expectTerms(b1, "iobuf", {{"io1", vpiOutput}, {"io2", vpiInput}, {"dir", vpiInput}});
  expectTerms(b2, "iobuf", {{"io2", vpiOutput}, {"io1", vpiInput}, {"dir", vpiInput}});
}

// CHK3: not n (o, a) in module unordered.
TEST_F(GateMinTypMaxTest, UnorderedTerminals) {
  const hldb::Primitive *const n = getPrim("unordered", "n");
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getPrimType(), vpiNotPrim);
  expectTerms(n, "unordered", {{"o", vpiOutput}, {"a", vpiInput}});
}

// The delay controls of the always block of clkgen, in order.
static std::vector<const hldb::DelayControl *> clkgenDelays() {
  std::vector<const hldb::DelayControl *> result;
  const hldb::Module *const m =
      hldb::findByDefName<hldb::Module>("clkgen", GateMinTypMaxTest::design()->getAllModules());
  if ((m == nullptr) || (m->getProcesses() == nullptr)) return result;
  for (const hldb::Any *const proc : *m->getProcesses()) {
    const hldb::Always *const a = any_cast<hldb::Always>(proc);
    if (a == nullptr) continue;
    const hldb::Begin *const b = a->getStmt<hldb::Begin>();
    if ((b == nullptr) || (b->getStmts() == nullptr)) continue;
    for (const hldb::Any *const s : *b->getStmts()) {
      if (const hldb::DelayControl *const d = any_cast<hldb::DelayControl>(s)) result.emplace_back(d);
    }
  }
  return result;
}

// CHK2: #(95:100:105) and #(min_hi:typ_hi:max_hi).
TEST_F(GateMinTypMaxTest, ProceduralDelays) {
  const std::vector<const hldb::DelayControl *> ds = clkgenDelays();
  ASSERT_EQ(ds.size(), 2u);
  EXPECT_EQ(exprText(ds[0]->getDelay()), "95:100:105");
  EXPECT_EQ(exprText(ds[1]->getDelay()), "min_hi:typ_hi:max_hi");
}

// CHK2: min_hi, typ_hi and max_hi in the second delay control refer to the parameters.
TEST_F(GateMinTypMaxTest, ProceduralDelayParamsBind) {
  const std::vector<const hldb::DelayControl *> ds = clkgenDelays();
  ASSERT_EQ(ds.size(), 2u);
  const hldb::Operation *const op = ds[1]->getDelay<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 3u);
  const hldb::Module *const m = getModule("clkgen");
  ASSERT_NE(m, nullptr);
  const char *const names[] = {"min_hi", "typ_hi", "max_hi"};
  for (size_t i = 0; i < 3; ++i) {
    const hldb::RefObj *const r = any_cast<hldb::RefObj>(op->getOperands()->at(i));
    ASSERT_NE(r, nullptr) << names[i];
    const hldb::Parameter *const param = hldb::findByName<hldb::Parameter>(names[i], m->getParameters());
    ASSERT_NE(param, nullptr) << names[i];
    EXPECT_EQ(r->getActual(), param) << names[i];
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(GateMinTypMaxTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
