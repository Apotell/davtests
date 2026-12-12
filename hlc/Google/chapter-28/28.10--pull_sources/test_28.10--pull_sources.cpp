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

// IEEE 1800-2023 Sec 28.10: a pullup places 1, a pulldown 0, on the net of its terminal. "The
//   signals
// that these sources place on nets shall have pull strength in the absence of a strength
// specification. If there is a strength1 specification on a pullup source or a strength0
// specification on a pulldown source, the signals shall have the strength specified. A strength0
// specification on a pullup source and a strength1 specification on a pulldown source shall be
// ignored." LRM example: pullup (strong1) p1 (neta), p2 (netb);. Checked: type, terminal, and the
// strength of the value each source drives (strength1 of pullups, strength0 of pulldowns).
// Source: tests/Google/chapter-28/28.10--pull_sources.sv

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
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class PullSourcesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.10--pull_sources.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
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

// CHK1-CHK4: type and terminal of each source.
TEST_F(PullSourcesTest, TypesAndTerminals) {
  const std::vector<std::tuple<const char *, int32_t, const char *>> cases = {
      {"p1", vpiPullupPrim, "neta"},    {"p2", vpiPullupPrim, "netb"},    {"pu0", vpiPullupPrim, "netc"},
      {"pd0", vpiPulldownPrim, "netd"}, {"pd1", vpiPulldownPrim, "nete"}, {"pu2", vpiPullupPrim, "netf"},
      {"pd2", vpiPulldownPrim, "netg"}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", std::get<0>(c));
    ASSERT_NE(p, nullptr) << std::get<0>(c);
    EXPECT_EQ(p->getPrimType(), std::get<1>(c)) << std::get<0>(c);
    EXPECT_EQ(p->getAnyType(), hldb::AnyType::Gate) << std::get<0>(c);
    expectTerms(p, "top", {{std::get<2>(c), vpiOutput}});
  }
}

// CHK1/CHK4: a strength1 on a pullup is the strength of the 1 it drives.
TEST_F(PullSourcesTest, PullupStrength1) {
  const std::pair<const char *, int32_t> cases[] = {
      {"p1", vpiStrongDrive}, {"p2", vpiStrongDrive}, {"pu2", vpiWeakDrive}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    EXPECT_EQ(p->getStrength1(), c.second) << c.first;
  }
}

// CHK3/CHK4: a strength0 on a pulldown is the strength of the 0 it drives.
TEST_F(PullSourcesTest, PulldownStrength0) {
  const std::pair<const char *, int32_t> cases[] = {{"pd1", vpiWeakDrive}, {"pd2", vpiStrongDrive}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    EXPECT_EQ(p->getStrength0(), c.second) << c.first;
  }
}

// CHK2: "The signals that these sources place on nets shall have pull strength in the absence of a
// strength specification."
TEST_F(PullSourcesTest, DefaultPullStrength) {
  const hldb::Primitive *const pu0 = getPrim("top", "pu0");
  const hldb::Primitive *const pd0 = getPrim("top", "pd0");
  ASSERT_NE(pu0, nullptr);
  ASSERT_NE(pd0, nullptr);
  EXPECT_EQ(pu0->getStrength1(), vpiPullDrive);
  EXPECT_EQ(pd0->getStrength0(), vpiPullDrive);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(PullSourcesTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
