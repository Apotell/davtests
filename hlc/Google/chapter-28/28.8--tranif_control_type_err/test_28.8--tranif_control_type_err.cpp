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

// IEEE 1800-2023 Sec 28.8: "The control input shall be one of three types: A 4-state net, a 4-state
// variable, or a 2-state variable." Sec 6.11.2 defines 4-state and 2-state among the integer types
// (4-state: logic, reg, integer, time; 2-state: for example bit and int), and Sec 6.12 makes real a
// non-integer type, so a real variable is neither, and a net of the user-defined net type rNet
//   (real)
// is not a 4-state net. Both controls are errors. Checked: an error on each switch, and the legal
//   lines as written.
// Source: tests/Google/chapter-28/28.8--tranif_control_type_err.sv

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

#include <cstdint>
#include <string>
#include <string_view>

namespace hlc {

class TranifControlTypeErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.8--tranif_control_type_err.hlc"}); }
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

// The legal lines: module top, its wires, the real variable r and the rNet net rn.
TEST_F(TranifControlTypeErrTest, LegalLinesAreModeled) {
  expectModuleSpan("top", 31, 37);
  expectNet("top", "a", vpiWire);
  expectNet("top", "b", vpiWire);
  const hldb::Variable *const r = any_cast<hldb::Variable>(getDecl("top", "r"));
  ASSERT_NE(r, nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::RealTypespec>(r), nullptr);
  const hldb::Net *const rn = any_cast<hldb::Net>(getDecl("top", "rn"));
  ASSERT_NE(rn, nullptr);
  const hldb::Typedef *const nt = hldb::getNettype(rn);
  ASSERT_NE(nt, nullptr);
  EXPECT_EQ(nt->getName(), std::string_view("rNet"));
  EXPECT_TRUE(nt->getIsNettype());
}

// Both errors are semantic: the file has no fatal and no syntax error.
TEST_F(TranifControlTypeErrTest, NoFatalOrSyntaxError) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

// The legal resolution function rsum of rNet: automatic, real, input drivers, an assignment of 0.0 and
// a foreach loop (Sec 6.6.7).
TEST_F(TranifControlTypeErrTest, ResolutionFunctionIsModeled) {
  const hldb::Net *const rn = any_cast<hldb::Net>(getDecl("top", "rn"));
  ASSERT_NE(rn, nullptr);
  const hldb::Typedef *const nt = hldb::getNettype(rn);
  ASSERT_NE(nt, nullptr);
  ASSERT_NE(nt->getResolutionFunc(), nullptr);
  const hldb::Function *const f = nt->getResolutionFunc()->getActual<hldb::Function>();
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
  const hldb::Assignment *const init = any_cast<hldb::Assignment>(body->getStmts()->at(0));
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(exprText(init->getRhs()), "0.0");
  const hldb::ForeachStmt *const loop = any_cast<hldb::ForeachStmt>(body->getStmts()->at(1));
  ASSERT_NE(loop, nullptr);
  ASSERT_NE(loop->getStmt(), nullptr);
  EXPECT_EQ(loop->getStmt()->getAnyType(), hldb::AnyType::Assignment);
}

// the control input r is a real variable.
TEST_F(TranifControlTypeErrTest, RealVariableControl) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "r", 35, 20), nullptr);
}

// the control input rn is a net of the real user-defined net type rNet.
TEST_F(TranifControlTypeErrTest, RealNettypeControl) {
  EXPECT_NE(findEvent(EventType::CompIllegalPrimitiveTerminal, "rn", 36, 20), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
