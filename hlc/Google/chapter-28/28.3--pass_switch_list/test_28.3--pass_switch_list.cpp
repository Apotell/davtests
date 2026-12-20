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

// IEEE 1800-2023 Sec 28.3, Syntax 28-1: "pass_switchtype pass_switch_instance { ,
//   pass_switch_instance
// }" (no strength, no delay) and "pass_en_switchtype [ delay2 ] pass_enable_switch_instance { ,
// pass_enable_switch_instance }"; pass_switch_instance ::= [ name_of_instance ] ( inout_terminal ,
// inout_terminal ); pass_enable_switch_instance ::= [ name_of_instance ] ( inout_terminal ,
// inout_terminal , enable_terminal ). Checked: every instance of the tran, rtran, tranif0 and
//   rtranif1
// lists has the type and delay of its declaration and its own terminals; the two data terminals are
// inout and the enable terminal is an input.
// Source: tests/Google/chapter-28/28.3--pass_switch_list.sv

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

class PassSwitchListTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.3--pass_switch_list.hlc"}); }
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

  // 'expr' refers (through any selects) to the declaration 'name' of module 'mod', which must exist.
  static ::testing::AssertionResult refersTo(const hldb::Any *expr, std::string_view mod, std::string_view name) {
    const hldb::Any *const decl = getDecl(mod, name);
    if (decl == nullptr) return ::testing::AssertionFailure() << "no declaration '" << name << "' in " << mod;
    if (rootActual(expr) != decl) return ::testing::AssertionFailure() << "does not refer to '" << name << "'";
    return ::testing::AssertionSuccess();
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
  EXPECT_EQ(PassSwitchListTest::delays(p), dl) << p->getName();
}

// The terminals of 'p' refer to the nets 'nets' in order.
static void expectNets(const hldb::Primitive *p, const std::vector<const char *> &nets) {
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getPrimTerms(), nullptr) << p->getName();
  ASSERT_EQ(p->getPrimTerms()->size(), nets.size()) << p->getName();
  for (size_t i = 0; i < nets.size(); ++i) {
    EXPECT_TRUE(PassSwitchListTest::refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", nets[i]))
        << p->getName() << " " << i;
  }
}

// CHK1: three tran switches without delay, each on its own two nets; the second has no name.
TEST_F(PassSwitchListTest, TranList) {
  const hldb::Primitive *const t2 = getUnnamedPrim("top", vpiTranPrim, "c");
  expectPrim(getPrim("top", "t1"), vpiTranPrim, 0, 0, {});
  expectPrim(t2, vpiTranPrim, 0, 0, {});
  expectPrim(getPrim("top", "t3"), vpiTranPrim, 0, 0, {});
  expectNets(getPrim("top", "t1"), {"a", "b"});
  expectNets(t2, {"c", "d"});
  expectNets(getPrim("top", "t3"), {"a", "d"});
  ASSERT_NE(t2, nullptr);
  EXPECT_EQ(t2->getName(), std::string_view(""));
}

// CHK2: two rtran switches without delay.
TEST_F(PassSwitchListTest, RtranList) {
  expectPrim(getPrim("top", "r1"), vpiRtranPrim, 0, 0, {});
  expectPrim(getPrim("top", "r2"), vpiRtranPrim, 0, 0, {});
  expectNets(getPrim("top", "r1"), {"a", "c"});
  expectNets(getPrim("top", "r2"), {"b", "d"});
}

// CHK3: the delay (1, 2) on both tranif0 switches.
TEST_F(PassSwitchListTest, Tranif0List) {
  expectPrim(getPrim("top", "f1"), vpiTranif0Prim, 0, 0, {"1", "2"});
  expectPrim(getPrim("top", "f2"), vpiTranif0Prim, 0, 0, {"1", "2"});
  expectNets(getPrim("top", "f1"), {"a", "b", "en"});
  expectNets(getPrim("top", "f2"), {"c", "d", "en"});
}

// CHK4: the delay 4 on both rtranif1 switches; the first has no name.
TEST_F(PassSwitchListTest, Rtranif1List) {
  const hldb::Primitive *const g1 = getUnnamedPrim("top", vpiRtranif1Prim, "b");
  expectPrim(g1, vpiRtranif1Prim, 0, 0, {"4"});
  expectPrim(getPrim("top", "g2"), vpiRtranif1Prim, 0, 0, {"4"});
  expectNets(g1, {"b", "c", "en"});
  expectNets(getPrim("top", "g2"), {"b", "d", "en"});
  ASSERT_NE(g1, nullptr);
  EXPECT_EQ(g1->getName(), std::string_view(""));
}

// CHK1-CHK4: the data terminals are inout_terminals, the enable terminal is an input_terminal.
TEST_F(PassSwitchListTest, TerminalDirections) {
  std::vector<std::pair<std::string, const hldb::Primitive *>> prims;
  for (const char *const name : {"t1", "t3", "r1", "r2", "f1", "f2", "g2"})
    prims.emplace_back(name, getPrim("top", name));
  prims.emplace_back("unnamed tran", getUnnamedPrim("top", vpiTranPrim, "c"));
  prims.emplace_back("unnamed rtranif1", getUnnamedPrim("top", vpiRtranif1Prim, "b"));
  for (const auto &[name, p] : prims) {
    ASSERT_NE(p, nullptr) << name;
    ASSERT_NE(p->getPrimTerms(), nullptr) << name;
    for (const hldb::PrimTerm *const term : *p->getPrimTerms()) {
      EXPECT_EQ(term->getDirection(), (term->getTermIndex() < 2) ? vpiInout : vpiInput)
          << name << " terminal " << term->getTermIndex();
    }
  }
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(PassSwitchListTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
