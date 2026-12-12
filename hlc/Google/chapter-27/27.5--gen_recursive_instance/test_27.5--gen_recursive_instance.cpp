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

// IEEE 1800-2023 Sec 27.5: "Conditional generate constructs make it possible for a module to
// contain an instantiation of itself. ... With proper use of parameters, the resulting recursion
// can be made to terminate ... Because of the rules for determining top-level modules, a module
// containing an instantiation of itself will not be a top-level module." Module r instantiates
// itself with N - 1 inside 'if (N > 0) begin : sub', so the recursion stops at N == 0.
// Source: tests/Google/chapter-27/27.5--gen_recursive_instance.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenRecursiveInstanceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_recursive_instance.hlc"}); }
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

  static constexpr const char *kElab =
      "HLC builds the definition model only (no elaborated hierarchy); this check needs the elaborated model.";
};

TEST_F(GenRecursiveInstanceTest, SelfInstanceInsideConditionalBlock) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("r", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const gt = gi->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr);
  EXPECT_EQ(gt->getOpType(), vpiGtOp);
  const hldb::GenBlock *const sub = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(sub, nullptr);
  EXPECT_EQ(sub->getName(), std::string_view("sub"));
  const hldb::RefInstance *const u = hldb::findByName<hldb::RefInstance>("u", sub->getRefInstances());
  ASSERT_NE(u, nullptr);
  ASSERT_NE(u->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = u->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getDefName(), std::string_view("r"));
}

TEST_F(GenRecursiveInstanceTest, SelfInstanceDecrementsN) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("r", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::GenBlock *const sub = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(sub, nullptr);
  const hldb::RefInstance *const u = hldb::findByName<hldb::RefInstance>("u", sub->getRefInstances());
  ASSERT_NE(u, nullptr);
  ASSERT_NE(u->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = u->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  ASSERT_NE(mt->getParamAssigns(), nullptr);
  ASSERT_EQ(mt->getParamAssigns()->size(), 1u);
  const hldb::ParamAssign *const pa = mt->getParamAssigns()->at(0);
  EXPECT_TRUE(pa->getConnByName()) << ".N(N - 1)";
  const hldb::Operation *const sub1 = pa->getRhs<hldb::Operation>();
  ASSERT_NE(sub1, nullptr);
  EXPECT_EQ(sub1->getOpType(), vpiSubOp);
  ASSERT_NE(sub1->getOperands(), nullptr);
  ASSERT_FALSE(sub1->getOperands()->empty());
  const hldb::Module *const r = getModule("r");
  ASSERT_NE(r, nullptr);
  EXPECT_EQ(rootActual(sub1->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("N", r->getParameters()));
}

TEST_F(GenRecursiveInstanceTest, OnlyTopIsTopLevel) {
  if (!m_design->getElaborated())
    GTEST_SKIP() << "Top-level modules (Sec 23.3.1) are known only after elaboration. " << kElab;
  const hldb::Module *const top = getModule("top");
  const hldb::Module *const r = getModule("r");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(r, nullptr);
  EXPECT_TRUE(top->getTopModule());
  EXPECT_FALSE(r->getTopModule()) << "27.5: a module containing an instantiation of itself is not top-level";
}

TEST_F(GenRecursiveInstanceTest, HeaderAndTopInstance) {
  const hldb::Module *const r = getModule("r");
  ASSERT_NE(r, nullptr);
  expectParam(r->getParameters(), "N", "3", false);
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("r", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::Operation *const gt = gi->getCondition<hldb::Operation>();
  ASSERT_NE(gt, nullptr);
  ASSERT_NE(gt->getOperands(), nullptr);
  ASSERT_EQ(gt->getOperands()->size(), 2u);
  EXPECT_EQ(rootActual(gt->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("N", r->getParameters()));
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gt->getOperands()->at(1));
    ASSERT_NE(c, nullptr) << "N > 0";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "N > 0";
  }

  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const u0 = hldb::findByName<hldb::RefInstance>("u0", top->getRefInstances());
  ASSERT_NE(u0, nullptr) << "r u0 ();";
  ASSERT_NE(u0->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = u0->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getDefName(), std::string_view("r"));
  EXPECT_TRUE((mt->getParamAssigns() == nullptr) || mt->getParamAssigns()->empty()) << "u0 overrides nothing";
}

TEST_F(GenRecursiveInstanceTest, CompilesWithoutErrors) {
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
