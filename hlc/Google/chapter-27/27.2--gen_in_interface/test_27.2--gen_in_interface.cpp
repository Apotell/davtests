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

// IEEE 1800-2023 Sec 27.2 / Syntax 27-1 (footnote 35): within an interface_declaration a
// generate_item is an interface_or_generate_item. Interface bus holds an if-generate (block
// wide, with a variable and a continuous assignment reading the interface's req) and a loop
// generate (block lane).
// Source: tests/Google/chapter-27/27.2--gen_in_interface.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_var.h>
#include <hldb/interface.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class GenInInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_in_interface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The first statement of type T in a generate block.
  template <typename T>
  static const T *firstStmt(const hldb::GenBlock *block) {
    if ((block == nullptr) || (block->getStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const s : *block->getStmts()) {
      if (const T *const t = any_cast<T>(s)) return t;
    }
    return nullptr;
  }

  // What the reference at the root of a (possibly nested) select is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while ((expr != nullptr) && (expr->getAnyType() != hldb::AnyType::RefObj)) {
      const hldb::Select *const sel = any_cast<hldb::Select>(expr);
      if (sel == nullptr) return nullptr;
      expr = sel->getPrefix();
    }
    return (expr == nullptr) ? nullptr : static_cast<const hldb::RefObj *>(expr)->getActual();
  }

  // Loop generate scheme of 'gf': initialization 'genvar = init', a condition with operator
  // 'condOp' whose first operand is the genvar, and one iteration.
  static void expectScheme(const hldb::GenFor *gf, std::string_view genvar, std::string_view init, int32_t condOp) {
    ASSERT_NE(gf, nullptr) << genvar;
    ASSERT_NE(gf->getForInitStmts(), nullptr) << genvar;
    ASSERT_EQ(gf->getForInitStmts()->size(), 1u) << genvar;
    const hldb::Assignment *const a = any_cast<hldb::Assignment>(gf->getForInitStmts()->at(0));
    ASSERT_NE(a, nullptr) << genvar;
    const hldb::Any *lhs = a->getLhs();
    if ((lhs != nullptr) && (lhs->getAnyType() == hldb::AnyType::RefObj)) {
      lhs = static_cast<const hldb::RefObj *>(lhs)->getActual();
    }
    const hldb::GenVar *const v = any_cast<hldb::GenVar>(lhs);
    ASSERT_NE(v, nullptr) << genvar;
    EXPECT_EQ(v->getName(), genvar);
    const hldb::Constant *const c = a->getRhs<hldb::Constant>();
    ASSERT_NE(c, nullptr) << genvar;
    EXPECT_EQ(c->getDecompile(), init) << genvar;
    const hldb::Operation *const cond = gf->getCondition<hldb::Operation>();
    ASSERT_NE(cond, nullptr) << genvar;
    EXPECT_EQ(cond->getOpType(), condOp) << genvar;
    ASSERT_NE(cond->getOperands(), nullptr) << genvar;
    ASSERT_EQ(cond->getOperands()->size(), 2u) << genvar;
    EXPECT_EQ(rootActual(cond->getOperands()->at(0)), v) << genvar;
    ASSERT_NE(gf->getForIncStmts(), nullptr) << genvar;
    EXPECT_EQ(gf->getForIncStmts()->size(), 1u) << genvar;
  }

  // What the second operand of a loop generate condition is bound to (or the constant itself).
  static const hldb::Any *condBound(const hldb::GenFor *gf) {
    if (gf == nullptr) return nullptr;
    const hldb::Operation *const cond = gf->getCondition<hldb::Operation>();
    if ((cond == nullptr) || (cond->getOperands() == nullptr) || (cond->getOperands()->size() != 2)) return nullptr;
    const hldb::Any *const rhs = cond->getOperands()->at(1);
    return (rhs->getAnyType() == hldb::AnyType::Constant) ? rhs : rootActual(rhs);
  }

  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("bus", m_design->getAllInterfaces());
  }
};

TEST_F(GenInInterfaceTest, HeaderAndVariable) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr) << "interface bus ... endinterface";
  EXPECT_EQ(bus->getStartLine(), 23u) << "interface bus ... endinterface";
  EXPECT_EQ(bus->getEndLine(), 32u) << "interface bus ... endinterface";

  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", bus->getParameters());
  ASSERT_NE(n, nullptr);
  EXPECT_FALSE(n->getLocalParam());
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(n->getExpr());
    ASSERT_NE(c, nullptr) << "N = 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "N = 2";
  }
  EXPECT_NE(hldb::findByName<hldb::Variable>("req", bus->getVariables()), nullptr) << "req";
}

TEST_F(GenInInterfaceTest, IfGenerateBlockWide) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr);
  ASSERT_NE(bus->getGenStmts(), nullptr);
  ASSERT_EQ(bus->getGenStmts()->size(), 2u);
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(bus->getGenStmts()->at(0));
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const gt = gi->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr) << "N > 1";
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  ASSERT_NE(gt->getOperands(), nullptr);
  ASSERT_EQ(gt->getOperands()->size(), 2u);
  EXPECT_EQ(rootActual(gt->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("N", bus->getParameters()));
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gt->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "> 1";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "> 1";
  }

  const hldb::GenBlock *const wide = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(wide, nullptr) << "wide";
  EXPECT_EQ((wide)->getName(), std::string_view("wide"));
  ASSERT_NE(wide, nullptr) << "begin : wide ... end";
  EXPECT_EQ(wide->getStartLine(), 25u) << "begin : wide ... end";
  EXPECT_EQ(wide->getEndLine(), 28u) << "begin : wide ... end";

  const hldb::Variable *const both = hldb::findByName<hldb::Variable>("both", wide->getVariables());
  ASSERT_NE(both, nullptr) << "logic both";
  const hldb::ContAssign *const ca = firstStmt<hldb::ContAssign>(wide);
  ASSERT_NE(ca, nullptr) << "assign both = &req";
  EXPECT_EQ(rootActual(ca->getLhs()), both);
  const hldb::Operation *const andr = ca->getRhs<hldb::Operation>();
  ASSERT_NE(andr, nullptr);
  EXPECT_EQ(andr->getOpType(), vpiUnaryAndOp);
  ASSERT_NE(andr->getOperands(), nullptr);
  ASSERT_EQ(andr->getOperands()->size(), 1u);
  EXPECT_EQ(rootActual(andr->getOperands()->at(0)), hldb::findByName<hldb::Variable>("req", bus->getVariables()));
}

TEST_F(GenInInterfaceTest, LoopGenerateBlockLane) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr);
  ASSERT_NE(bus->getGenStmts(), nullptr);
  ASSERT_EQ(bus->getGenStmts()->size(), 2u);
  const hldb::GenFor *const gf = any_cast<hldb::GenFor>(bus->getGenStmts()->at(1));
  expectScheme(gf, "i", "0", vpiLtOp);
  if (HasFatalFailure()) return;
  EXPECT_EQ(condBound(gf), hldb::findByName<hldb::Parameter>("N", bus->getParameters()));
  const hldb::GenBlock *const lane = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(lane, nullptr) << "lane";
  EXPECT_EQ((lane)->getName(), std::string_view("lane"));
  ASSERT_NE(lane, nullptr) << "begin : lane ... end";
  EXPECT_EQ(lane->getStartLine(), 29u) << "begin : lane ... end";
  EXPECT_EQ(lane->getEndLine(), 31u) << "begin : lane ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("ack", lane->getVariables()), nullptr) << "ack";
}

TEST_F(GenInInterfaceTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
