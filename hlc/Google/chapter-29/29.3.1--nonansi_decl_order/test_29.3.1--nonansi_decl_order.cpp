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

// IEEE 1800-2023 Sec 29.3.1: "The first form, udp_nonansi_declaration, shall begin with the keyword
// primitive, followed by an identifier, which shall be the name of the UDP. This in turn shall be
// followed by a comma-separated list of port names enclosed in parentheses, which shall be followed
// by a semicolon. The UDP definition header shall be followed by port declarations and a state
// table. [...] The second form, udp_ansi_declaration, [...] shall be followed by a comma-separated
// list of port declarations enclosed in parentheses, followed by a semicolon. The UDP definition
// header shall be followed by a state table." Sec 29.3.4: "The order of the input state fields of
// each row of the state table is taken directly from the port list in the UDP definition header. It
// is not related to the order of the input port declarations." Sec 29.8: "The terminal connection
// order is as specified in the UDP definition." Checked: a header (y, b, a) whose inputs are
// declared as "input a, b;" before "output y;": the model gives the ports in header order (y, b,
// a), not in declaration order, and the instance has the terminals o, i0 and i1 in order (with the
// header order, i0 connects to b and i1 to a); the file compiles without errors.
// Source: tests/Google/chapter-29/29.3.1--nonansi_decl_order.sv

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

class NonansiDeclOrderTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.1--nonansi_decl_order.hlc"}); }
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

// CHK1, CHK2: the port order is the header's (y, b, a), not the declarations' (a, b, y).
TEST_F(NonansiDeclOrderTest, Definition) {
  expectUdp("u_sel", 29, 39, vpiCombPrim, IoList{{"y", vpiOutput}, {"b", vpiInput}, {"a", vpiInput}},
            {"0 1 : 1", "1 ? : 0", "0 0 : 0"});
}

// CHK3: the terminals are o (output), i0 and i1, in order; with the port order checked in Definition, i0
// connects to b and i1 to a.
TEST_F(NonansiDeclOrderTest, Instance) {
  expectUdpInstance("top", getPrim("top", "u1"), "u_sel", {{"o", vpiOutput}, {"i0", vpiInput}, {"i1", vpiInput}});
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(NonansiDeclOrderTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
