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
//   defined
// net types or a user-defined net type and a built-in net type." Only tran, tranif1 and tranif0 may
// be connected to nets of user-defined net types; rtran devices connect only to scalar nets or
// bit-selects of vector nets. t1 connects rNet and sNet, t2 connects rNet and wire, t3 is an rtran
//   on
// rNet nets.
// Source: tests/Google/chapter-28/28.8--tran_udnt_err.sv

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

class TranUdntErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.8--tran_udnt_err.hlc"}); }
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

  // Module 'mod' exists and spans the lines 'first' (module header) to 'last' (endmodule).
  static void expectModuleSpan(std::string_view mod, uint32_t first, uint32_t last) {
    const hldb::Module *const m = getModule(mod);
    ASSERT_NE(m, nullptr) << mod;
    EXPECT_EQ(m->getStartLine(), first) << mod;
    EXPECT_EQ(m->getEndLine(), last) << mod;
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
};

// The resolution function rsum and the nettypes rNet and sNet that use it.
TEST_F(TranUdntErrTest, NettypesAreModeled) {
  const hldb::Net *const a = any_cast<hldb::Net>(getDecl("top", "a"));
  ASSERT_NE(a, nullptr);
  ASSERT_NE(hldb::getNettype(a), nullptr);
  ASSERT_NE(hldb::getNettype(a)->getResolutionFunc(), nullptr);
  const hldb::Function *const f = hldb::getNettype(a)->getResolutionFunc()->getActual<hldb::Function>();
  ASSERT_NE(f, nullptr);
  EXPECT_EQ(f->getName(), std::string_view("rsum"));
  EXPECT_TRUE(f->getAutomatic());
  EXPECT_NE(hldb::getTypespec<hldb::RealTypespec>(f->getReturn()), nullptr);
  ASSERT_NE(f->getIODecls(), nullptr);
  ASSERT_EQ(f->getIODecls()->size(), 1u);
  EXPECT_EQ(f->getIODecls()->front()->getName(), std::string_view("drivers"));
  const hldb::Begin *const body = f->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);
  EXPECT_EQ(body->getStmts()->at(0)->getAnyType(), hldb::AnyType::Assignment);
  EXPECT_EQ(body->getStmts()->at(1)->getAnyType(), hldb::AnyType::ForeachStmt);
  EXPECT_EQ(f->getEndLine(), 27);
  const std::pair<const char *, const char *> nets[] = {{"a", "rNet"}, {"c", "sNet"}};
  for (const auto &nn : nets) {
    const char *const name = nn.second;
    const hldb::Net *const net = any_cast<hldb::Net>(getDecl("top", nn.first));
    ASSERT_NE(net, nullptr) << name;
    const hldb::Typedef *const nt = hldb::getNettype(net);
    ASSERT_NE(nt, nullptr) << name;
    EXPECT_EQ(nt->getName(), std::string_view(name));
    EXPECT_TRUE(nt->getIsNettype()) << name;
    ASSERT_NE(nt->getResolutionFunc(), nullptr) << name;
    EXPECT_EQ(nt->getResolutionFunc()->getActual(), f) << name;
  }
}

// The nets: a and a2 of nettype rNet, c of nettype sNet, w and en wires.
TEST_F(TranUdntErrTest, NetsAreModeled) {
  expectModuleSpan("top", 32, 39);
  const std::pair<const char *, const char *> udnts[] = {{"a", "rNet"}, {"a2", "rNet"}, {"c", "sNet"}};
  for (const auto &u : udnts) {
    const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", u.first));
    ASSERT_NE(n, nullptr) << u.first;
    const hldb::Typedef *const nt = hldb::getNettype(n);
    ASSERT_NE(nt, nullptr) << u.first;
    EXPECT_EQ(nt->getName(), std::string_view(u.second)) << u.first;
  }
  expectNet("top", "w", vpiWire);
  expectNet("top", "en", vpiWire);
}

// The three switches as written: tran t1(a, c), tranif0 t2(a, w, en), rtran t3(a, a2).
TEST_F(TranUdntErrTest, SwitchesAreModeled) {
  const std::tuple<const char *, int32_t, std::vector<const char *>> cases[] = {
      {"t1", vpiTranPrim, {"a", "c"}}, {"t2", vpiTranif0Prim, {"a", "w", "en"}}, {"t3", vpiRtranPrim, {"a", "a2"}}};
  for (const auto &c : cases) {
    const hldb::Primitive *const p = getPrim("top", std::get<0>(c));
    ASSERT_NE(p, nullptr) << std::get<0>(c);
    EXPECT_EQ(p->getPrimType(), std::get<1>(c)) << std::get<0>(c);
    ASSERT_NE(p->getPrimTerms(), nullptr) << std::get<0>(c);
    ASSERT_EQ(p->getPrimTerms()->size(), std::get<2>(c).size()) << std::get<0>(c);
    for (size_t i = 0; i < std::get<2>(c).size(); ++i) {
      EXPECT_TRUE(refersTo(p->getPrimTerms()->at(i)->getExpr(), "top", std::get<2>(c)[i]))
          << std::get<0>(c) << " " << i;
    }
  }
}

// tran t1 connects nets of two different user-defined nettypes.
TEST_F(TranUdntErrTest, ErrorOnLine1) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "c", 36, 14), nullptr);
}

// tranif0 t2 connects a user-defined nettype and a built-in net.
TEST_F(TranUdntErrTest, ErrorOnLine2) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "w", 37, 17), nullptr);
}

// rtran t3 is connected to nets of a user-defined nettype.
TEST_F(TranUdntErrTest, ErrorOnLine3) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "a", 38, 12), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "a2", 38, 15), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
