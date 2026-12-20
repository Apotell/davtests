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

// IEEE 1800-2023 Sec 28.8: "The tranif1, tranif0, rtranif1, and rtranif0 devices shall have three
//   items
// in their terminal lists. The first two shall be bidirectional terminals that conduct signals to
//   and
// from the devices, and the third terminal shall connect to a control input. The control input
//   shall
// be one of three types: A 4-state net, a 4-state variable, or a 2-state variable." Checked:
//   control
// inputs that are a tri net and a wand net (4-state nets), a reg and a bit-select of a logic vector
// (4-state variables) and a bit-select of an int (2-state variable): each binds to its declaration
// and is the third terminal, an input; the first terminal is inout.
// Source: tests/Google/chapter-28/28.8--tranif_control_kinds.sv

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

#include <hldb/int_typespec.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace hlc {

class TranifControlKindsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.8--tranif_control_kinds.hlc"}); }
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
  if (!TranifControlKindsTest::refersTo(bs, "top", net))
    return ::testing::AssertionFailure() << "not a select of " << net;
  if (TranifControlKindsTest::exprText(bs->getIndex()) != index)
    return ::testing::AssertionFailure() << "index is not " << index;
  return ::testing::AssertionSuccess();
}

// The number of terminals of 'p'.
static size_t termCount(const hldb::Primitive *p) {
  return ((p == nullptr) || (p->getPrimTerms() == nullptr)) ? 0 : p->getPrimTerms()->size();
}

// CHK1-CHK3: each switch: its type, three terminals a, b and the control, the first inout and the third
// an input (the second terminal: SecondTerminalIsInout).
TEST_F(TranifControlKindsTest, SwitchesAndDirections) {
  const std::pair<const char *, int32_t> cases[] = {{"n1", vpiTranif1Prim},
                                                    {"n2", vpiTranif0Prim},
                                                    {"v1", vpiRtranif1Prim},
                                                    {"v2", vpiRtranif0Prim},
                                                    {"v3", vpiTranif1Prim}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", c.first);
    ASSERT_NE(p, nullptr) << c.first;
    EXPECT_EQ(p->getPrimType(), c.second) << c.first;
    ASSERT_EQ(termCount(p), 3u) << c.first;
    EXPECT_TRUE(refersTo(termOf(p, 0), "top", "a")) << c.first;
    EXPECT_TRUE(refersTo(termOf(p, 1), "top", "b")) << c.first;
    EXPECT_EQ(dirOf(p, 0), vpiInout) << c.first;
    EXPECT_EQ(dirOf(p, 2), vpiInput) << c.first;
  }
}

// CHK1-CHK3: the second terminal of each switch is bidirectional too.
TEST_F(TranifControlKindsTest, SecondTerminalIsInout) {
  for (const char *const name : {"n1", "n2", "v1", "v2", "v3"}) {
    const hldb::Primitive *const p = getPrim("top", name);
    ASSERT_NE(p, nullptr) << name;
    ASSERT_EQ(termCount(p), 3u) << name;
    EXPECT_EQ(dirOf(p, 1), vpiInout) << name;
  }
}

// CHK1: the controls tc (a tri net) and wc (a wand net).
TEST_F(TranifControlKindsTest, FourStateNetControls) {
  EXPECT_TRUE(refersTo(termOf(getPrim("top", "n1"), 2), "top", "tc"));
  EXPECT_TRUE(refersTo(termOf(getPrim("top", "n2"), 2), "top", "wc"));
  expectNet("top", "tc", vpiTri);
  expectNet("top", "wc", vpiWand);
}

// CHK2: the controls rg (a reg variable) and lv[2] (a bit of a logic variable).
TEST_F(TranifControlKindsTest, FourStateVariableControls) {
  EXPECT_TRUE(refersTo(termOf(getPrim("top", "v1"), 2), "top", "rg"));
  EXPECT_TRUE(bitSel(termOf(getPrim("top", "v2"), 2), "lv", "2"));
  for (const char *const name : {"rg", "lv"}) {
    const hldb::Variable *const v = any_cast<hldb::Variable>(getDecl("top", name));
    ASSERT_NE(v, nullptr) << name;
    EXPECT_NE(hldb::getTypespec<hldb::LogicTypespec>(v), nullptr) << name;
  }
}

// CHK3: the control iv[0] is a bit of the 2-state variable iv (int).
TEST_F(TranifControlKindsTest, TwoStateVariableControl) {
  EXPECT_TRUE(bitSel(termOf(getPrim("top", "v3"), 2), "iv", "0"));
  const hldb::Variable *const iv = any_cast<hldb::Variable>(getDecl("top", "iv"));
  ASSERT_NE(iv, nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(iv), nullptr);
}

// The data nets a and b.
TEST_F(TranifControlKindsTest, DataNets) {
  expectNet("top", "a", vpiWire);
  expectNet("top", "b", vpiWire);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(TranifControlKindsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
