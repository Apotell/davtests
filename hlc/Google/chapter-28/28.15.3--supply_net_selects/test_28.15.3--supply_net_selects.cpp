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

// IEEE 1800-2023 Sec 28.15.3: "The supply0 net type models ground connections. The supply1 net type
// models connections to power supplies. The supply0 and supply1 net types shall have supply driving
// strengths." Each bit of a supply0 or supply1 vector has a supply strength. Checked: bit-selects
// of a supply1 vector and of a supply0 vector as inputs of an and gate and a bufif1, and a part-
// select of the supply1 vector on the right side of a continuous assignment: the selects and the
// drivers, as written.
// Source: tests/Google/chapter-28/28.15.3--supply_net_selects.sv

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

class SupplyNetSelectsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.15.3--supply_net_selects.hlc"}); }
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
  const hldb::Module *const m = SupplyNetSelectsTest::getModule(mod);
  const hldb::Any *const decl = SupplyNetSelectsTest::getDecl(mod, lhs);
  if ((m == nullptr) || (decl == nullptr) || (m->getContAssigns() == nullptr)) return result;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (SupplyNetSelectsTest::rootActual(ca->getLhs()) == decl) result.emplace_back(ca);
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
  const std::string text = SupplyNetSelectsTest::exprText(ca->getRhs());
  if (text != rhs) return ::testing::AssertionFailure() << "rhs " << text;
  return ::testing::AssertionSuccess();
}

// 'strength' is unspecified (0) or the default 'def' given by the LRM.
static bool isDefault(int32_t strength, int32_t def) { return (strength == 0) || (strength == def); }

// The initial value of variable 'name' of module 'mod' as text, or "" when it has none.
static std::string initOf(std::string_view mod, std::string_view name) {
  const hldb::Variable *const v = any_cast<hldb::Variable>(SupplyNetSelectsTest::getDecl(mod, name));
  return ((v == nullptr) || (v->getExpr() == nullptr)) ? std::string() : SupplyNetSelectsTest::exprText(v->getExpr());
}

// The terminals of 'p' refer, in order, to the declarations 'names' of module top (directions are not
// checked here).
static ::testing::AssertionResult termsAre(const hldb::Primitive *p, const std::vector<std::string_view> &names) {
  if ((p == nullptr) || (p->getPrimTerms() == nullptr)) return ::testing::AssertionFailure() << "no terminals";
  if (p->getPrimTerms()->size() != names.size()) {
    return ::testing::AssertionFailure() << p->getPrimTerms()->size() << " terminals";
  }
  for (size_t i = 0; i < names.size(); ++i) {
    if (!SupplyNetSelectsTest::refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", names[i])) {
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
  const hldb::Net *const n = any_cast<hldb::Net>(SupplyNetSelectsTest::getDecl("top", name));
  return (n == nullptr) ? -1 : n->getChargeStrength();
}

// The net 'name' of module top, or nullptr.
static const hldb::Net *netOf(std::string_view name) {
  return any_cast<hldb::Net>(SupplyNetSelectsTest::getDecl("top", name));
}

// The values of the net delay of the net 'name' of module top, as text (empty: no net delay).
static std::vector<std::string> netDelay(std::string_view name) {
  const hldb::Net *const n = netOf(name);
  return (n == nullptr) ? std::vector<std::string>({"no net"}) : SupplyNetSelectsTest::delayList(n->getDelay());
}

// The net 'name' of module 'mod', or nullptr.
static const hldb::Net *netIn(std::string_view mod, std::string_view name) {
  return any_cast<hldb::Net>(SupplyNetSelectsTest::getDecl(mod, name));
}

// 'p' is a gate of type 'type' with the default strong strengths (0: none written).
static ::testing::AssertionResult isPlainGate(const hldb::Primitive *p, int32_t type) {
  if (p == nullptr) return ::testing::AssertionFailure() << "no primitive";
  if (p->getPrimType() != type) return ::testing::AssertionFailure() << "type " << p->getPrimType();
  if (!isDefault(p->getStrength0(), vpiStrongDrive))
    return ::testing::AssertionFailure() << "strength0 " << p->getStrength0();
  if (!isDefault(p->getStrength1(), vpiStrongDrive))
    return ::testing::AssertionFailure() << "strength1 " << p->getStrength1();
  return ::testing::AssertionSuccess();
}

// The port 'name' of module 'mod', or nullptr.
static const hldb::Port *portOf(std::string_view mod, std::string_view name) {
  const hldb::Module *const m = SupplyNetSelectsTest::getModule(mod);
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::Port>(name, m->getPorts());
}

// The instance 'name' of module 'mod', or nullptr.
static const hldb::RefInstance *instOf(std::string_view mod, std::string_view name) {
  const hldb::Module *const m = SupplyNetSelectsTest::getModule(mod);
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
}

// The named connection '.port(...)' of 'inst'; 'found' tells whether the connection is written.
static const hldb::Any *connOf(const hldb::RefInstance *inst, std::string_view port, bool &found) {
  found = false;
  if ((inst == nullptr) || (inst->getArguments() == nullptr)) return nullptr;
  const hldb::NamedArgument *const na = hldb::findByName<hldb::NamedArgument>(port, inst->getArguments());
  if (na == nullptr) return nullptr;
  found = true;
  return na->getHighConn();
}

// The bit-select 'expr' selects bit 'index' of the net 'name' of module top.
static ::testing::AssertionResult isBit(const hldb::Any *expr, std::string_view name, std::string_view index) {
  const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
  if (bs == nullptr) return ::testing::AssertionFailure() << "not a bit-select";
  if (!SupplyNetSelectsTest::refersTo(bs, "top", name)) return ::testing::AssertionFailure() << "not a bit of " << name;
  if (SupplyNetSelectsTest::exprText(bs->getIndex()) != index) {
    return ::testing::AssertionFailure() << "index " << SupplyNetSelectsTest::exprText(bs->getIndex());
  }
  return ::testing::AssertionSuccess();
}

// CHK1: the inputs of g1 and g2 are bits of the supply vectors.
TEST_F(SupplyNetSelectsTest, BitSelectInputs) {
  const hldb::Primitive *const g1 = getPrim("top", "g1");
  ASSERT_NE(g1, nullptr);
  EXPECT_EQ(g1->getPrimType(), vpiAndPrim);
  ASSERT_NE(g1->getPrimTerms(), nullptr);
  ASSERT_EQ(g1->getPrimTerms()->size(), 3u);
  EXPECT_TRUE(refersTo(g1->getPrimTerms()->at(0)->getExpr(), "top", "o1"));
  EXPECT_TRUE(isBit(g1->getPrimTerms()->at(1)->getExpr(), "vbus", "3"));
  EXPECT_TRUE(isBit(g1->getPrimTerms()->at(2)->getExpr(), "vbus", "0"));
  const hldb::Primitive *const g2 = getPrim("top", "g2");
  ASSERT_NE(g2, nullptr);
  EXPECT_EQ(g2->getPrimType(), vpiBufif1Prim);
  ASSERT_NE(g2->getPrimTerms(), nullptr);
  ASSERT_EQ(g2->getPrimTerms()->size(), 3u);
  EXPECT_TRUE(refersTo(g2->getPrimTerms()->at(0)->getExpr(), "top", "o2"));
  EXPECT_TRUE(isBit(g2->getPrimTerms()->at(1)->getExpr(), "gbus", "1"));
  EXPECT_TRUE(isBit(g2->getPrimTerms()->at(2)->getExpr(), "vbus", "2"));
}

// CHK2: o3 is assigned the part-select vbus[2:1].
TEST_F(SupplyNetSelectsTest, PartSelectInAssign) {
  const std::vector<const hldb::ContAssign *> d = driversOf("top", "o3");
  ASSERT_EQ(d.size(), 1u);
  const hldb::PartSelect *const ps = any_cast<hldb::PartSelect>(d[0]->getRhs());
  ASSERT_NE(ps, nullptr);
  ASSERT_NE(ps->getRange(), nullptr);
  EXPECT_TRUE(refersTo(ps, "top", "vbus"));
  EXPECT_EQ(exprText(ps->getRange()->getLeftExpr()), "2");
  EXPECT_EQ(exprText(ps->getRange()->getRightExpr()), "1");
}

// The supply vectors and the outputs.
TEST_F(SupplyNetSelectsTest, Nets) {
  expectNet("top", "vbus", vpiSupply1, "3", "0");
  expectNet("top", "gbus", vpiSupply0, "1", "0");
  expectNet("top", "o1", vpiWire);
  expectNet("top", "o2", vpiWire);
  expectNet("top", "o3", vpiWire, "1", "0");
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(SupplyNetSelectsTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
