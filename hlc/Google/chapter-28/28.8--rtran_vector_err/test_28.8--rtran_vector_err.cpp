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

// IEEE 1800-2023 Sec 28.8: "The bidirectional terminals of rtran, rtranif1, and rtranif0 devices
//   shall
// be connected only to scalar nets or bit-selects of vector nets." r1 connects whole 4-bit vectors
//   and
// r2 connects 2-bit part-selects.
// Source: tests/Google/chapter-28/28.8--rtran_vector_err.sv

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

namespace hlc {

class RtranVectorErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.8--rtran_vector_err.hlc"}); }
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

// The declarations: module top, the 4-bit nets p and q, and en.
TEST_F(RtranVectorErrTest, LegalLinesAreModeled) {
  expectModuleSpan("top", 24, 29);
  expectNet("top", "p", vpiWire, "3", "0");
  expectNet("top", "q", vpiWire, "3", "0");
  expectNet("top", "en", vpiWire);
}

// The two switches as written: rtran r1(p, q) and rtranif1 r2(p[1:0], q[1:0], en).
TEST_F(RtranVectorErrTest, SwitchesAreModeled) {
  const hldb::Primitive *const r1 = getPrim("top", "r1");
  ASSERT_NE(r1, nullptr);
  EXPECT_EQ(r1->getPrimType(), vpiRtranPrim);
  ASSERT_NE(r1->getPrimTerms(), nullptr);
  ASSERT_EQ(r1->getPrimTerms()->size(), 2u);
  EXPECT_TRUE(refersTo(r1->getPrimTerms()->at(0)->getExpr(), "top", "p"));
  EXPECT_TRUE(refersTo(r1->getPrimTerms()->at(1)->getExpr(), "top", "q"));
  const hldb::Primitive *const r2 = getPrim("top", "r2");
  ASSERT_NE(r2, nullptr);
  EXPECT_EQ(r2->getPrimType(), vpiRtranif1Prim);
  ASSERT_NE(r2->getPrimTerms(), nullptr);
  ASSERT_EQ(r2->getPrimTerms()->size(), 3u);
  const char *const nets[] = {"p", "q"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::PartSelect *const ps = r2->getPrimTerms()->at(i)->getExpr<hldb::PartSelect>();
    ASSERT_NE(ps, nullptr) << i;
    EXPECT_TRUE(refersTo(ps, "top", nets[i])) << i;
    ASSERT_NE(ps->getRange(), nullptr) << i;
    EXPECT_EQ(exprText(ps->getRange()->getLeftExpr()), "1") << i;
    EXPECT_EQ(exprText(ps->getRange()->getRightExpr()), "0") << i;
  }
  EXPECT_TRUE(refersTo(r2->getPrimTerms()->at(2)->getExpr(), "top", "en"));
}

// rtran r1 is connected to whole vector nets.
TEST_F(RtranVectorErrTest, ErrorOnLine1) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "p", 27, 12), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "q", 27, 15), nullptr);
}

// rtranif1 r2 is connected to part-selects.
TEST_F(RtranVectorErrTest, ErrorOnLine2) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "p", 28, 15), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "q", 28, 23), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
