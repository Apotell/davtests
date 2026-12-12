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

// IEEE 1800-2023 Sec 27.5 (NOTE): "begin-end keywords can also be used to disambiguate. However,
// this would violate the criteria for direct nesting, and an extra level of generate block
// hierarchy would be created." The inner if-generate is wrapped in block outer, so its block u1
// belongs to the scope of outer, and does not conflict with variable u1 of module m.
// Source: tests/Google/chapter-27/27.5--gen_begin_end_not_direct.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenBeginEndNotDirectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_begin_end_not_direct.hlc"}); }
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
};

TEST_F(GenBeginEndNotDirectTest, InnerBlockIsInsideOuterBlock) {
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::GenBlock *const outer = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(outer, nullptr) << "begin : outer creates a generate block";
  EXPECT_EQ(outer->getName(), std::string_view("outer"));
  const hldb::GenIf *const inner = firstItem<hldb::GenIf>(outer);
  ASSERT_NE(inner, nullptr);
  const hldb::GenBlock *const u1 = inner->getStmt<hldb::GenBlock>();
  ASSERT_NE(u1, nullptr);
  EXPECT_EQ(u1->getName(), std::string_view("u1"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", u1->getVariables()), nullptr);
}

TEST_F(GenBeginEndNotDirectTest, ParametersVariableAndConditions) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "P", "1", false);
  expectParam(m->getParameters(), "Q", "0", false);
  EXPECT_NE(hldb::findByName<hldb::Variable>("u1", m->getVariables()), nullptr) << "logic u1";
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const char *const params[] = {"P", "Q"};
  const char *const values[] = {"1", "0"};
  const hldb::GenIf *conds[] = {gi, firstItem<hldb::GenIf>(gi->getStmt<hldb::GenBlock>())};
  for (size_t k = 0; k < 2; ++k) {
    ASSERT_NE(conds[k], nullptr) << k;
    const hldb::Operation *const eq = conds[k]->getCondition<hldb::Operation>();
    ASSERT_NE(eq, nullptr) << k;
    EXPECT_EQ(eq->getOpType(), vpiEqOp);
    ASSERT_NE(eq->getOperands(), nullptr);
    ASSERT_EQ(eq->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(eq->getOperands()->at(0)), hldb::findByName<hldb::Parameter>(params[k], m->getParameters()));
    const hldb::Constant *const c = any_cast<hldb::Constant>(eq->getOperands()->at(1));
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->getDecompile(), std::string_view(values[k]));
  }
}

TEST_F(GenBeginEndNotDirectTest, CompilesWithoutErrors) {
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
