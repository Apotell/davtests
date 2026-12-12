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

// IEEE 1800-2023 Sec 27.3: generate block constructs "act the same as they would if they were in
// a module brought into existence with a module instantiation, except that object declarations
// from the enclosing scope can be referenced directly (see 23.9)." Block g declares r with
// module parameter W, calls module function inv on module port d, and its always_comb writes
// module variable q from module net en.
// Source: tests/Google/chapter-27/27.3--gen_block_upward_ref.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/return_stmt.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenBlockUpwardRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_block_upward_ref.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The index-th generate construct written directly in module 'name' (in textual order).
  template <typename T>
  static const T *genStmt(std::string_view name, size_t index) {
    const hldb::Module *const m = getModule(name);
    if ((m == nullptr) || (m->getGenStmts() == nullptr) || (index >= m->getGenStmts()->size())) return nullptr;
    return any_cast<T>(m->getGenStmts()->at(index));
  }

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

  // Parameter 'name' in 'params' with constant default 'value' and the given local-ness.
  template <typename C>
  static void expectParam(const C *params, std::string_view name, std::string_view value, bool local) {
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(name, params);
    ASSERT_NE(p, nullptr) << name;
    EXPECT_EQ(p->getLocalParam(), local) << name;
    const hldb::Constant *const c = p->getExpr<hldb::Constant>();
    ASSERT_NE(c, nullptr) << name;
    EXPECT_EQ(c->getDecompile(), value) << name;
  }

  // Ports of module 'name', in order, with their directions.
  static void expectPorts(std::string_view name, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getPorts(), nullptr) << name;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << name;
    for (size_t k = 0; k < ports.size(); ++k) {
      const hldb::Port *const p = m->getPorts()->at(k);
      EXPECT_EQ(p->getName(), ports[k].first) << name << " port " << k;
      EXPECT_EQ(p->getDirection(), ports[k].second) << name << " port " << ports[k].first;
    }
  }
};

TEST_F(GenBlockUpwardRefTest, ModuleDeclarations) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 34u) << "module m ... endmodule";

  expectParam(m->getParameters(), "W", "4", false);
  expectPorts("m", {{"d", vpiInput}});
  EXPECT_NE(hldb::findByName<hldb::Variable>("q", m->getVariables()), nullptr) << "logic [W-1:0] q";
  const hldb::Net *const en = hldb::findByName<hldb::Net>("en", m->getNets());
  ASSERT_NE(en, nullptr) << "wire en";
  EXPECT_EQ(en->getNetType(), vpiWire);
  const hldb::Function *const inv = hldb::findByName<hldb::Function>("inv", m->getTaskFuncs());
  ASSERT_NE(inv, nullptr) << "function inv ... endfunction";
  EXPECT_EQ(inv->getStartLine(), 26u) << "function inv ... endfunction";
  EXPECT_EQ(inv->getEndLine(), 28u) << "function inv ... endfunction";

  const hldb::ReturnStmt *const ret = inv->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "return ~x;";
  const hldb::Operation *const neg = ret->getCondition<hldb::Operation>();
  ASSERT_NE(neg, nullptr);
  EXPECT_EQ(neg->getOpType(), vpiBitNegOp);
}

TEST_F(GenBlockUpwardRefTest, BlockUsesModuleParameterAndFunction) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if (W > 2) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 29u) << "if (W > 2) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 33u) << "if (W > 2) begin : g ... end";

  const hldb::Operation *const gt = gi->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr);
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  ASSERT_NE(gt->getOperands(), nullptr);
  ASSERT_EQ(gt->getOperands()->size(), 2u);
  EXPECT_EQ(rootActual(gt->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("W", m->getParameters()));
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gt->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "> 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "> 2";
  }

  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr) << "g";
  EXPECT_EQ((g)->getName(), std::string_view("g"));

  const hldb::Variable *const r = hldb::findByName<hldb::Variable>("r", g->getVariables());
  ASSERT_NE(r, nullptr) << "logic [W-1:0] r";
  const hldb::ContAssign *const ca = firstStmt<hldb::ContAssign>(g);
  ASSERT_NE(ca, nullptr) << "assign r = inv(d)";
  EXPECT_EQ(rootActual(ca->getLhs()), r);
  const hldb::FuncCall *const call = ca->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("inv", m->getTaskFuncs()))
      << "23.9: upward reference";
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  EXPECT_EQ(rootActual(call->getArguments()->at(0)->getHighConn()), hldb::findByName<hldb::Net>("d", m->getNets()));
}

TEST_F(GenBlockUpwardRefTest, AlwaysCombWritesModuleVariable) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr);
  const hldb::Always *const al = firstStmt<hldb::Always>(g);
  ASSERT_NE(al, nullptr) << "always_comb q = en ? r : d;";
  EXPECT_EQ(al->getAlwaysType(), vpiAlwaysComb);
  const hldb::Assignment *const a = al->getStmt<hldb::Assignment>();
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(rootActual(a->getLhs()), hldb::findByName<hldb::Variable>("q", m->getVariables()));
  const hldb::Operation *const cond = a->getRhs<hldb::Operation>();
  ASSERT_NE(cond, nullptr);
  EXPECT_EQ(cond->getOpType(), vpiConditionOp);
  ASSERT_NE(cond->getOperands(), nullptr);
  ASSERT_EQ(cond->getOperands()->size(), 3u);
  EXPECT_EQ(rootActual(cond->getOperands()->at(0)), hldb::findByName<hldb::Net>("en", m->getNets()));
  EXPECT_EQ(rootActual(cond->getOperands()->at(1)), hldb::findByName<hldb::Variable>("r", g->getVariables()));
  EXPECT_EQ(rootActual(cond->getOperands()->at(2)), hldb::findByName<hldb::Net>("d", m->getNets()));
}

TEST_F(GenBlockUpwardRefTest, CompilesWithoutErrors) {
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
