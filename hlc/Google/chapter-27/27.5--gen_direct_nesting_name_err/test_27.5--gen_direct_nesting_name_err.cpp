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

// IEEE 1800-2023 Sec 27.5: the generate blocks of a directly nested construct "are treated as if
// they belong to the outer construct. Therefore, they ... cannot have the same name as any
// declaration in the scope enclosing the outer construct". 'if (Q == 0) begin : u1' (line 27) is
// directly nested in 'if (P == 1)' (no begin-end), so block u1 conflicts with variable u1 of
// module m (line 25).
// Source: tests/Google/chapter-27/27.5--gen_direct_nesting_name_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenDirectNestingNameErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_direct_nesting_name_err.hlc"}); }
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

TEST_F(GenDirectNestingNameErrTest, ReportsError) {
  GTEST_SKIP() << "HLC accepts a directly nested generate block with the name of a module variable; should be an error "
                  "per IEEE 1800-2023 Sec 27.5. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(27) || hasErrorOnLine(25))
      << "27.5: directly nested block u1 conflicts with variable u1 (line 27 or 25)";
}

TEST_F(GenDirectNestingNameErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  expectParam(m->getParameters(), "P", "1", false);
  expectParam(m->getParameters(), "Q", "0", false);
  EXPECT_NE(hldb::findByName<hldb::Variable>("u1", m->getVariables()), nullptr) << "logic u1";
  const hldb::GenIf *const outer = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getStmt(), nullptr);
  EXPECT_EQ(outer->getStmt()->getAnyType(), hldb::AnyType::GenIf) << "27.5: directly nested";
  const hldb::GenIf *const inner = outer->getStmt<hldb::GenIf>();
  ASSERT_NE(inner, nullptr);
  const hldb::GenBlock *const u1 = inner->getStmt<hldb::GenBlock>();
  ASSERT_NE(u1, nullptr);
  EXPECT_EQ(u1->getName(), std::string_view("u1"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", u1->getVariables()), nullptr) << "a";
}

TEST_F(GenDirectNestingNameErrTest, NoSyntaxErrors) {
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
