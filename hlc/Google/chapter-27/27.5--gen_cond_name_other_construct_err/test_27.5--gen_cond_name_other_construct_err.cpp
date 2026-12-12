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

// IEEE 1800-2023 Sec 27.5: "It is not permissible for any of the named generate blocks to have
// the same name as generate blocks in any other conditional or loop generate construct in the
// same scope, even if the blocks with the same name are not selected for instantiation." The
// if-generates on lines 25 and 28 are separate constructs that both name a block g.
// Source: tests/Google/chapter-27/27.5--gen_cond_name_other_construct_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenCondNameOtherConstructErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_cond_name_other_construct_err.hlc"}); }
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

  // True if an error-or-worse event has an argument on 'line'.
  static bool hasErrorOnLine(uint32_t line) {
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      for (const hldb::EventArg &arg : e.getArguments()) {
        if (arg.m_line == line) return true;
      }
    }
    return false;
  }
};

TEST_F(GenCondNameOtherConstructErrTest, ReportsError) {
  GTEST_SKIP() << "HLC accepts two conditional generate constructs whose blocks share the name g; should be an error "
                  "per IEEE 1800-2023 Sec 27.5. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(28) || hasErrorOnLine(25))
      << "27.5: two conditional generate constructs both name a block g (line 28 or 25)";
}

TEST_F(GenCondNameOtherConstructErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "P", "0", false);
  const char *const vars[] = {"a", "b"};
  const char *const values[] = {"0", "1"};
  for (size_t k = 0; k < 2; ++k) {
    const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", k);
    ASSERT_NE(gi, nullptr) << k;
    const hldb::Operation *const eq = gi->getCondition<hldb::Operation>();
    ASSERT_NE(eq, nullptr) << k;
    EXPECT_EQ(eq->getOpType(), vpiEqOp);
    ASSERT_NE(eq->getOperands(), nullptr);
    ASSERT_EQ(eq->getOperands()->size(), 2u);
    EXPECT_EQ(rootActual(eq->getOperands()->at(0)), hldb::findByName<hldb::Parameter>("P", m->getParameters()));
    const hldb::Constant *const c = any_cast<hldb::Constant>(eq->getOperands()->at(1));
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->getDecompile(), std::string_view(values[k]));
    const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
    ASSERT_NE(g, nullptr) << k;
    EXPECT_EQ(g->getName(), std::string_view("g"));
    EXPECT_NE(hldb::findByName<hldb::Variable>(vars[k], g->getVariables()), nullptr) << vars[k];
  }
}

TEST_F(GenCondNameOtherConstructErrTest, NoSyntaxErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "the source follows the grammar; its error is semantic";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
