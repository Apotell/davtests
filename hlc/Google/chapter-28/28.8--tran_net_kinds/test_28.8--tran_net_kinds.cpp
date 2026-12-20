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

// IEEE 1800-2023 Sec 28.8: "A bidirectional switch may not connect nets of two different user-
//   defined net
// types or a user-defined net type and a built-in net type." Nets of different built-in net types
//   can
// be connected, and "Both bidirectional terminals shall unconditionally conduct signals to and from
// the devices". Checked: a tran between tri0 and tri1 nets, an rtran between wand and wor nets, a
// tranif1 between a trireg and a wire, and an rtranif0 on a supply0 net: the net type of each
// terminal net and the terminals of each switch.
// Source: tests/Google/chapter-28/28.8--tran_net_kinds.sv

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
#include <tuple>
#include <utility>
#include <vector>

namespace hlc {

class TranNetKindsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.8--tran_net_kinds.hlc"}); }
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

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// The expression of terminal 'index' of 'p', or nullptr.
static const hldb::Any *termOf(const hldb::Primitive *p, size_t index) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr) || (index >= p->getPrimTerms()->size())) return nullptr;
  return p->getPrimTerms()->at(index)->getExpr();
}

// The direction of terminal 'index' of 'p', or 0.
static int32_t dirOf(const hldb::Primitive *p, size_t index) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr) || (index >= p->getPrimTerms()->size())) return 0;
  return p->getPrimTerms()->at(index)->getDirection();
}

// 'expr' is the bit-select net[index] of module top.
static ::testing::AssertionResult bitSel(const hldb::Any *expr, std::string_view net, std::string_view index) {
  const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
  if (bs == nullptr) return ::testing::AssertionFailure() << "not a bit-select";
  if (!TranNetKindsTest::refersTo(bs, "top", net)) return ::testing::AssertionFailure() << "not a select of " << net;
  if (TranNetKindsTest::exprText(bs->getIndex()) != index)
    return ::testing::AssertionFailure() << "index is not " << index;
  return ::testing::AssertionSuccess();
}

// The number of terminals of 'p'.
static size_t termCount(const hldb::Primitive *p) {
  return ((p == nullptr) || (p->getPrimTerms() == nullptr)) ? 0 : p->getPrimTerms()->size();
}

// CHK1-CHK4: the type of each switch and the nets of its terminals, in order.
TEST_F(TranNetKindsTest, Switches) {
  const std::tuple<const char *, int32_t, std::vector<const char *>> cases[] = {
      {"x1", vpiTranPrim, {"t0", "t1"}},
      {"x2", vpiRtranPrim, {"wa", "wo"}},
      {"x3", vpiTranif1Prim, {"tr", "w", "en"}},
      {"x4", vpiRtranif0Prim, {"g", "w", "en"}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", std::get<0>(c));
    ASSERT_NE(p, nullptr) << std::get<0>(c);
    EXPECT_EQ(p->getPrimType(), std::get<1>(c)) << std::get<0>(c);
    ASSERT_EQ(termCount(p), std::get<2>(c).size()) << std::get<0>(c);
    for (size_t i = 0; i < std::get<2>(c).size(); ++i) {
      EXPECT_TRUE(refersTo(termOf(p, i), "top", std::get<2>(c)[i])) << std::get<0>(c) << " " << i;
    }
    EXPECT_TRUE(delays(p).empty()) << std::get<0>(c);
  }
}

// CHK1-CHK4: the two data terminals of each switch are inout, the control of x3 and x4 is an input.
TEST_F(TranNetKindsTest, TerminalDirections) {
  const std::pair<const char *, size_t> cases[] = {{"x1", 2}, {"x2", 2}, {"x3", 3}, {"x4", 3}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    ASSERT_EQ(termCount(p), c.second) << c.first;
    EXPECT_EQ(dirOf(p, 0), vpiInout) << c.first;
    EXPECT_EQ(dirOf(p, 1), vpiInout) << c.first;
    if (c.second == 3) EXPECT_EQ(dirOf(p, 2), vpiInput) << c.first;
  }
}

// CHK1-CHK4: the net type of each net.
TEST_F(TranNetKindsTest, NetTypes) {
  const std::pair<const char *, int32_t> cases[] = {{"t0", vpiTri0}, {"t1", vpiTri1},   {"wa", vpiWand},
                                                    {"wo", vpiWor},  {"tr", vpiTriReg}, {"g", vpiSupply0},
                                                    {"w", vpiWire},  {"en", vpiWire}};
  for (const auto &c : cases) expectNet("top", c.first, c.second);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(TranNetKindsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
