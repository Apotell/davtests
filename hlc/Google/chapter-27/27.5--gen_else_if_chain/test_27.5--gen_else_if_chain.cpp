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

// IEEE 1800-2023 Sec 27.5: "The most common use of this would be to create an if-else-if
// generate scheme with any number of else-if clauses, all of which can have generate blocks with
// the same name because only one will be selected for instantiation." Each else-if is directly
// nested in the previous else, so all four blocks named impl belong to one construct.
// Source: tests/Google/chapter-27/27.5--gen_else_if_chain.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenElseIfChainTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_else_if_chain.hlc"}); }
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

  // The first item of type T among 'items'.
  template <typename T, typename C>
  static const T *firstOf(const C *items) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) return t;
    }
    return nullptr;
  }

  // The first item of type T in a generate block. IEEE 1800-2023 Sec 37.85 lists the items of a gen scope
  // by kind: continuous assignments (vpiContAssign), processes (vpiProcess) and, as in a module, nested
  // generate constructs (vpiGenStmt).
  template <typename T>
  static const T *firstItem(const hldb::GenBlock *block) {
    if (block == nullptr) return nullptr;
    if (const T *const t = firstOf<T>(block->getContAssigns())) return t;
    if (const T *const t = firstOf<T>(block->getProcesses())) return t;
    return firstOf<T>(block->getGenStmts());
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

TEST_F(GenElseIfChainTest, HeaderAndChain) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 36u) << "module m ... endmodule";

  expectParam(m->getParameters(), "MODE", "2", false);
  expectPorts("m", {{"a", vpiInput}, {"b", vpiInput}, {"y", vpiOutput}});
  ASSERT_NE(m->getGenStmts(), nullptr);
  EXPECT_EQ(m->getGenStmts()->size(), 1u) << "one generate construct";
}

TEST_F(GenElseIfChainTest, FourAlternatives) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::Parameter *const mode = hldb::findByName<hldb::Parameter>("MODE", m->getParameters());
  ASSERT_NE(mode, nullptr);
  const char *const values[] = {"0", "1", "2"};
  const int32_t ops[] = {vpiBitAndOp, vpiBitOrOp, vpiBitXorOp};
  const uint32_t starts[] = {24, 27, 30};
  const hldb::GenIfElse *gie = genStmt<hldb::GenIfElse>("m", 0);
  for (size_t k = 0; k < 3; ++k) {
    ASSERT_NE(gie, nullptr) << k;
    const hldb::Operation *const eq = gie->getCondition<hldb::Operation>();
    ASSERT_NE(eq, nullptr) << k;
    EXPECT_EQ(eq->getOpType(), vpiEqOp);
    ASSERT_NE(eq->getOperands(), nullptr);
    ASSERT_EQ(eq->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(eq->getOperands()->at(0)), mode) << k;
    const hldb::Constant *const c = any_cast<hldb::Constant>(eq->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << k;
    EXPECT_EQ(c->getDecompile(), std::string_view(values[k]));
    const hldb::GenBlock *const impl = gie->getStmt<hldb::GenBlock>();
    ASSERT_NE(impl, nullptr) << k;
    EXPECT_EQ(impl->getName(), std::string_view("impl"));
    EXPECT_EQ(impl->getStartLine(), starts[k]);
    EXPECT_EQ(impl->getEndLine(), starts[k] + 2);
    const hldb::ContAssign *const ca = firstItem<hldb::ContAssign>(impl);
    ASSERT_NE(ca, nullptr) << k;
    EXPECT_EQ(rootActual(ca->getLhs()), hldb::findByName<hldb::Variable>("y", m->getVariables())) << k;
    const hldb::Operation *const op = ca->getRhs<hldb::Operation>();
    ASSERT_NE(op, nullptr) << k;
    EXPECT_EQ(op->getOpType(), ops[k]) << k;
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_EQ(op->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(op->getOperands()->at(0)), hldb::findByName<hldb::Net>("a", m->getNets())) << k;
    EXPECT_EQ(rootActual(op->getOperands()->at(1)), hldb::findByName<hldb::Net>("b", m->getNets())) << k;
    if (k < 2) {
      ASSERT_NE(gie->getElseStmt(), nullptr) << k;
      EXPECT_EQ(gie->getElseStmt()->getAnyType(), hldb::AnyType::GenIfElse) << "27.5: else-if is directly nested";
      gie = gie->getElseStmt<hldb::GenIfElse>();
    }
  }
  ASSERT_NE(gie, nullptr);
  const hldb::GenBlock *const last = gie->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(last, nullptr) << "impl";
  EXPECT_EQ((last)->getName(), std::string_view("impl"));
  ASSERT_NE(last, nullptr) << "else begin : impl ... end";
  EXPECT_EQ(last->getStartLine(), 33u) << "else begin : impl ... end";
  EXPECT_EQ(last->getEndLine(), 35u) << "else begin : impl ... end";

  const hldb::ContAssign *const ca = firstItem<hldb::ContAssign>(last);
  ASSERT_NE(ca, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(ca->getRhs());
    ASSERT_NE(c, nullptr) << "assign y = 1'b0";
    EXPECT_EQ(c->getDecompile(), std::string_view("1'b0")) << "assign y = 1'b0";
  }
}

TEST_F(GenElseIfChainTest, CompilesWithoutErrors) {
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
