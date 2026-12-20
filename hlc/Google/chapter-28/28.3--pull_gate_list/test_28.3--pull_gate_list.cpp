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

// IEEE 1800-2023 Sec 28.3, Syntax 28-1: "pulldown [ pulldown_strength ] pull_gate_instance { ,
// pull_gate_instance }" and the same for pullup; pull_gate_instance ::= [ name_of_instance ] (
// output_terminal ). A.2.2.2: pullup_strength ::= ( strength0 , strength1 ) | ( strength1 ,
//   strength0
// ) | ( strength1 ), and pulldown_strength the same with ( strength0 ) as its single form. Checked:
// every instance of each list has the strength of its declaration (both pair orders and the single
// form), one output terminal on its own net, and an unnamed instance has no name.
// Source: tests/Google/chapter-28/28.3--pull_gate_list.sv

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

class PullGateListTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3--pull_gate_list.hlc"}); }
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

// 'p' has primitive type 'primType', the delays 'dl' and, unless 0, the strengths 's0' and 's1'.
static void expectPrim(const hldb::Primitive *p, int32_t primType, int32_t s0, int32_t s1,
                       const std::vector<std::string> &dl) {
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getPrimType(), primType) << p->getName();
  if (s0 != 0) EXPECT_EQ(p->getStrength0(), s0) << p->getName();
  if (s1 != 0) EXPECT_EQ(p->getStrength1(), s1) << p->getName();
  EXPECT_EQ(PullGateListTest::delays(p), dl) << p->getName();
}

// CHK1: strength0 pull and strength1 strong on both pullups.
TEST_F(PullGateListTest, PullupPairList) {
  const hldb::Primitive *const u2 = getUnnamedPrim("top", vpiPullupPrim, "p2");
  expectPrim(getPrim("top", "u1"), vpiPullupPrim, vpiPullDrive, vpiStrongDrive, {});
  expectPrim(u2, vpiPullupPrim, vpiPullDrive, vpiStrongDrive, {});
  expectTerms(getPrim("top", "u1"), "top", {{"p1", vpiOutput}});
  expectTerms(u2, "top", {{"p2", vpiOutput}});
}

// CHK2: the strength1 part first: strength0 weak, strength1 supply on both pullups.
TEST_F(PullGateListTest, PullupReversedPairList) {
  expectPrim(getPrim("top", "u3"), vpiPullupPrim, vpiWeakDrive, vpiSupplyDrive, {});
  expectPrim(getPrim("top", "u4"), vpiPullupPrim, vpiWeakDrive, vpiSupplyDrive, {});
  expectTerms(getPrim("top", "u3"), "top", {{"p3", vpiOutput}});
  expectTerms(getPrim("top", "u4"), "top", {{"p4", vpiOutput}});
}

// CHK3: the single (strength0) form: strength0 strong on both pulldowns.
TEST_F(PullGateListTest, PulldownSingleStrengthList) {
  expectPrim(getPrim("top", "d1"), vpiPulldownPrim, vpiStrongDrive, 0, {});
  expectPrim(getPrim("top", "d2"), vpiPulldownPrim, vpiStrongDrive, 0, {});
  expectTerms(getPrim("top", "d1"), "top", {{"p5", vpiOutput}});
  expectTerms(getPrim("top", "d2"), "top", {{"p6", vpiOutput}});
}

// CHK4: three pulldowns, the second unnamed, each on its own net.
TEST_F(PullGateListTest, PulldownList) {
  const hldb::Primitive *const d4 = getUnnamedPrim("top", vpiPulldownPrim, "p2");
  expectPrim(getPrim("top", "d3"), vpiPulldownPrim, 0, 0, {});
  expectPrim(d4, vpiPulldownPrim, 0, 0, {});
  expectPrim(getPrim("top", "d5"), vpiPulldownPrim, 0, 0, {});
  expectTerms(getPrim("top", "d3"), "top", {{"p1", vpiOutput}});
  expectTerms(d4, "top", {{"p2", vpiOutput}});
  expectTerms(getPrim("top", "d5"), "top", {{"p3", vpiOutput}});
}

// CHK1/CHK4: name_of_instance is optional.
TEST_F(PullGateListTest, UnnamedInstances) {
  for (const int32_t type : {vpiPullupPrim, vpiPulldownPrim}) {
    const hldb::Primitive *const p = getUnnamedPrim("top", type, "p2");
    ASSERT_NE(p, nullptr) << type;
    EXPECT_EQ(p->getName(), std::string_view("")) << type;
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(PullGateListTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
