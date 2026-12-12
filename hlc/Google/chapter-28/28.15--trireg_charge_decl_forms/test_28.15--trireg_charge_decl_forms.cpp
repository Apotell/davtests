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

// IEEE 1800-2023 Sec 28.15: "The tri0, tri1, supply0, and supply1 net types [...] shall generate
// signals with specific strength levels. The trireg declaration [...] can specify either of two
// signal strength levels other than a default strength level." Syntax 6-2: net_type [
// drive_strength | charge_strength ] [ vectored | scalared ] data_type_or_implicit [ delay3 ]
// list_of_net_decl_assignments. Checked: the charge strengths large, small and medium together with
// vectored, signed, scalared, a packed range, a three-value delay and a declaration list (each
// trireg of the list takes the charge strength): the charge strengths, the ranges, the vectored and
// scalared flags and the delay, as written.
// Source: tests/Google/chapter-28/28.15--trireg_charge_decl_forms.sv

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
#include <vector>

namespace hlc {

class TriregChargeDeclFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.15--trireg_charge_decl_forms.hlc"}); }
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

// The continuous assignments of module 'mod' that drive 'lhs', in source order.
static std::vector<const hldb::ContAssign *> driversOf(std::string_view mod, std::string_view lhs) {
  std::vector<const hldb::ContAssign *> result;
  const hldb::Module *const m = TriregChargeDeclFormsTest::getModule(mod);
  const hldb::Any *const decl = TriregChargeDeclFormsTest::getDecl(mod, lhs);
  if ((m == nullptr) || (decl == nullptr) || (m->getContAssigns() == nullptr)) return result;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (TriregChargeDeclFormsTest::rootActual(ca->getLhs()) == decl) result.emplace_back(ca);
  }
  return result;
}

// 'p' is a primitive of type 'type' with strength0 's0' and strength1 's1'.
static ::testing::AssertionResult isPrim(const hldb::Primitive *p, int32_t type, int32_t s0, int32_t s1) {
  if (p == nullptr) return ::testing::AssertionFailure() << "no primitive";
  if (p->getPrimType() != type) return ::testing::AssertionFailure() << "type " << p->getPrimType();
  if (p->getStrength0() != s0) return ::testing::AssertionFailure() << "strength0 " << p->getStrength0();
  if (p->getStrength1() != s1) return ::testing::AssertionFailure() << "strength1 " << p->getStrength1();
  return ::testing::AssertionSuccess();
}

// 'ca' has strength0 's0', strength1 's1' and the right-hand side text 'rhs'.
static ::testing::AssertionResult isAssign(const hldb::ContAssign *ca, int32_t s0, int32_t s1, std::string_view rhs) {
  if (ca == nullptr) return ::testing::AssertionFailure() << "no assignment";
  if (ca->getStrength0() != s0) return ::testing::AssertionFailure() << "strength0 " << ca->getStrength0();
  if (ca->getStrength1() != s1) return ::testing::AssertionFailure() << "strength1 " << ca->getStrength1();
  const std::string text = TriregChargeDeclFormsTest::exprText(ca->getRhs());
  if (text != rhs) return ::testing::AssertionFailure() << "rhs " << text;
  return ::testing::AssertionSuccess();
}

// 'strength' is unspecified (0) or the default 'def' given by the LRM.
static bool isDefault(int32_t strength, int32_t def) { return (strength == 0) || (strength == def); }

// The initial value of variable 'name' of module 'mod' as text, or "" when it has none.
static std::string initOf(std::string_view mod, std::string_view name) {
  const hldb::Variable *const v = any_cast<hldb::Variable>(TriregChargeDeclFormsTest::getDecl(mod, name));
  return ((v == nullptr) || (v->getExpr() == nullptr)) ? std::string()
                                                       : TriregChargeDeclFormsTest::exprText(v->getExpr());
}

// The terminals of 'p' refer, in order, to the declarations 'names' of module top (directions are not
// checked here).
static ::testing::AssertionResult termsAre(const hldb::Primitive *p, const std::vector<std::string_view> &names) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr)) return ::testing::AssertionFailure() << "no terminals";
  if (p->getPrimTerms()->size() != names.size()) {
    return ::testing::AssertionFailure() << p->getPrimTerms()->size() << " terminals";
  }
  for (size_t i = 0; i < names.size(); ++i) {
    if (!TriregChargeDeclFormsTest::refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", names[i])) {
      return ::testing::AssertionFailure() << "terminal " << i << " is not " << names[i];
    }
  }
  return ::testing::AssertionSuccess();
}

// 'p' is a switch of type 'type' with no delay and no strength of its own.
static ::testing::AssertionResult isSwitch(const hldb::Primitive *p, int32_t type) {
  if (p == nullptr) return ::testing::AssertionFailure() << "no primitive";
  if (p->getPrimType() != type) return ::testing::AssertionFailure() << "type " << p->getPrimType();
  if ((p->getDelays() != nullptr) && !p->getDelays()->empty()) return ::testing::AssertionFailure() << "has delays";
  if ((p->getStrength0() != 0) || (p->getStrength1() != 0)) return ::testing::AssertionFailure() << "has a strength";
  return ::testing::AssertionSuccess();
}

// The charge strength of the trireg net 'name' of module top, or -1.
static int32_t chargeOf(std::string_view name) {
  const hldb::Net *const n = any_cast<hldb::Net>(TriregChargeDeclFormsTest::getDecl("top", name));
  return (n == nullptr) ? -1 : n->getChargeStrength();
}

// The net 'name' of module top, or nullptr.
static const hldb::Net *netOf(std::string_view name) {
  return any_cast<hldb::Net>(TriregChargeDeclFormsTest::getDecl("top", name));
}

// The values of the net delay of the net 'name' of module top, as text (empty: no net delay).
static std::vector<std::string> netDelay(std::string_view name) {
  const hldb::Net *const n = netOf(name);
  return (n == nullptr) ? std::vector<std::string>({"no net"}) : TriregChargeDeclFormsTest::delayList(n->getDelay());
}

// CHK1: both nets of the list are vectored trireg nets of charge strength large.
TEST_F(TriregChargeDeclFormsTest, ChargeStrengthForList) {
  for (const char *const name : {"tv1", "tv2"}) {
    expectNet("top", name, vpiTriReg, "7", "0");
    EXPECT_EQ(chargeOf(name), vpiLargeCharge) << name;
    const hldb::Net *const n = netOf(name);
    ASSERT_NE(n, nullptr) << name;
    EXPECT_TRUE(n->getExplicitVectored()) << name;
  }
}

// CHK2: the signed small trireg ts and the scalared medium trireg tm.
TEST_F(TriregChargeDeclFormsTest, SignedAndScalared) {
  expectNet("top", "ts", vpiTriReg, "3", "0");
  EXPECT_EQ(chargeOf("ts"), vpiSmallCharge);
  const hldb::Net *const ts = netOf("ts");
  ASSERT_NE(ts, nullptr);
  const hldb::LogicTypespec *const lt =
      (ts->getTypespec() == nullptr) ? nullptr : any_cast<hldb::LogicTypespec>(ts->getTypespec()->getActual());
  ASSERT_NE(lt, nullptr);
  EXPECT_TRUE(lt->getSigned());
  expectNet("top", "tm", vpiTriReg, "1", "0");
  EXPECT_EQ(chargeOf("tm"), vpiMediumCharge);
  const hldb::Net *const tm = netOf("tm");
  ASSERT_NE(tm, nullptr);
  EXPECT_TRUE(tm->getExplicitScalared());
  EXPECT_FALSE(tm->getExplicitVectored());
}

// CHK3: td keeps the charge strength large and the delay (1, 2, 3).
TEST_F(TriregChargeDeclFormsTest, ChargeStrengthWithDelay) {
  expectNet("top", "td", vpiTriReg, "3", "0");
  EXPECT_EQ(chargeOf("td"), vpiLargeCharge);
  EXPECT_EQ(netDelay("td"), std::vector<std::string>({"1", "2", "3"}));
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(TriregChargeDeclFormsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
