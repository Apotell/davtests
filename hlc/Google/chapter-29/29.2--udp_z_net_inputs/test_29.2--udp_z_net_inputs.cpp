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

// IEEE 1800-2023 Sec 29.2: "The z values passed to UDP inputs shall be treated the same as x
// values." (repeated in Sec 29.3.5). Only a z in a table entry is illegal; a z value reaching an
// input terminal is legal. Sec 6.7.1: "The default initialization value for a net shall be the
// value z."; tri is a net type like wire (Sec 6.6.1). Checked: a UDP instance whose inputs are an
// undriven tri net and a wire assigned 1'bz: the terminals refer to those nets; the file compiles
// without errors.
// Source: tests/Google/chapter-29/29.2--udp_z_net_inputs.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/table_entry.h>
#include <hldb/udp.h>
#include <hldb/udp_defn.h>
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

class UdpZNetInputsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.2--udp_z_net_inputs.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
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

  // Named primitive instance 'name' (gate, switch or UDP) of module 'mod'.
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

  // The rows of the state table of 'udp', as written (the value of each table entry), in order.
  static std::vector<std::string> rows(const hldb::UdpDefn *udp) {
    std::vector<std::string> result;
    if ((udp == nullptr) || (udp->getTableEntries() == nullptr)) return result;
    for (const hldb::TableEntry *const e : *udp->getTableEntries()) {
      const hldb::Constant *const c = any_cast<hldb::Constant>(e->getValue());
      result.emplace_back((c == nullptr) ? std::string("?") : std::string(c->getValue()));
    }
    return result;
  }

  // The port declarations of 'udp' in order: name and direction.
  static std::vector<std::pair<std::string, int32_t>> ioDecls(const hldb::UdpDefn *udp) {
    std::vector<std::pair<std::string, int32_t>> result;
    if ((udp == nullptr) || (udp->getIODecls() == nullptr)) return result;
    for (const hldb::IODecl *const io : *udp->getIODecls()) {
      result.emplace_back(std::string(io->getName()), io->getDirection());
    }
    return result;
  }

  // UDP 'name' exists, spans the lines 'first' (primitive) to 'last' (endprimitive), has primitive type
  // 'primType', the port declarations 'io' in header order and the table rows 'table' in order.
  static void expectUdp(std::string_view name, uint32_t first, uint32_t last, int32_t primType,
                        const std::vector<std::pair<std::string, int32_t>> &io, const std::vector<std::string> &table) {
    const hldb::UdpDefn *const d = getUdp(name);
    ASSERT_NE(d, nullptr) << name;
    EXPECT_EQ(d->getStartLine(), first) << name;
    EXPECT_EQ(d->getEndLine(), last) << name;
    EXPECT_EQ(d->getPrimType(), primType) << name;
    EXPECT_EQ(ioDecls(d), io) << name;
    EXPECT_EQ(rows(d), table) << name;
  }

  // The primitive instance p of module mod is a UDP instance of 'defn' with the terminals 'terms'.
  static void expectUdpInstance(std::string_view mod, const hldb::Primitive *p, std::string_view defn,
                                const std::vector<std::pair<std::string_view, int32_t>> &terms) {
    ASSERT_NE(p, nullptr);
    ASSERT_EQ(p->getAnyType(), hldb::AnyType::Udp) << p->getName();
    const hldb::Udp *const u = any_cast<hldb::Udp>(p);
    EXPECT_EQ(u->getDefName(), defn) << p->getName();
    ASSERT_NE(getUdp(defn), nullptr) << defn;
    EXPECT_EQ(u->getUdpDefn(), getUdp(defn)) << p->getName();
    EXPECT_EQ(u->getPrimType(), getUdp(defn)->getPrimType()) << p->getName();
    expectTerms(p, mod, terms);
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

using IoList = std::vector<std::pair<std::string, int32_t>>;

// udp_or is a combinational UDP with the output y, the inputs a and b, and three rows.
TEST_F(UdpZNetInputsTest, Definition) {
  expectUdp("udp_or", 26, 34, vpiCombPrim, IoList{{"y", vpiOutput}, {"a", vpiInput}, {"b", vpiInput}},
            {"1 ? : 1", "? 1 : 1", "0 0 : 0"});
}

// The text of terminal 'index' of instance 'name' of top.
static std::string term(std::string_view name, size_t index) {
  const hldb::Primitive *const p = UdpZNetInputsTest::getPrim("top", name);
  if ((p == nullptr) || (p->getPrimTerms() == nullptr) || (p->getPrimTerms()->size() <= index)) return "<none>";
  return UdpZNetInputsTest::exprText(p->getPrimTerms()->at(index)->getExpr());
}

// CHK1: the inputs of u1 are the tri net t and the wire w.
TEST_F(UdpZNetInputsTest, ZNets) {
  expectUdpInstance("top", getPrim("top", "u1"), "udp_or", {{"y1", vpiOutput}, {"t", vpiInput}, {"w", vpiInput}});
  const hldb::Net *const t = any_cast<hldb::Net>(getDecl("top", "t"));
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getNetType(), vpiTri);
  const hldb::Net *const w = any_cast<hldb::Net>(getDecl("top", "w"));
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(w->getNetType(), vpiWire);
  ASSERT_NE(w->getValue(), nullptr);
  EXPECT_EQ(exprText(w->getValue()), "1'bz");
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(UdpZNetInputsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
