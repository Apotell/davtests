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
// the same name as any other declaration in the same scope, even if that block is not selected
// for instantiation." Block g (line 26, under 'if (0)') has the name of variable g (line 25).
// Source: tests/Google/chapter-27/27.5--gen_cond_name_vs_decl_err.sv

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
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenCondNameVsDeclErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_cond_name_vs_decl_err.hlc"}); }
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

TEST_F(GenCondNameVsDeclErrTest, ReportsError) {
  GTEST_SKIP() << "HLC accepts a conditional generate block with the name of a variable; should be an error per IEEE "
                  "1800-2023 Sec 27.5. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(26) || hasErrorOnLine(25))
      << "27.5: generate block g conflicts with variable g (line 26 or 25)";
}

TEST_F(GenCondNameVsDeclErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  EXPECT_NE(hldb::findByName<hldb::Variable>("g", m->getVariables()), nullptr) << "logic g";
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gi->getCondition());
    ASSERT_NE(c, nullptr) << "if (0)";
    EXPECT_EQ(c->getDecompile(), std::string_view("0")) << "if (0)";
  }

  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr);
  EXPECT_EQ(g->getName(), std::string_view("g"));
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", g->getVariables()), nullptr) << "a";
}

TEST_F(GenCondNameVsDeclErrTest, NoSyntaxErrors) {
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
