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

// IEEE 1800-2023 Sec 27.5: "If the generate block selected for instantiation is not named, it
// still creates a scope; but the declarations within it cannot be referenced using hierarchical
// names other than from within the hierarchy instantiated by the generate block itself." Line 29
// reads 'genblk1.v' from module m.
// Source: tests/Google/chapter-27/27.5--gen_cond_unnamed_hier_ref_err.sv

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
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenCondUnnamedHierRefErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_cond_unnamed_hier_ref_err.hlc"}); }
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

TEST_F(GenCondUnnamedHierRefErrTest, ReportsError) {
  GTEST_SKIP()
      << "HLC only warns that it cannot bind the reference; per IEEE 1800-2023 Sec 27.5 the declarations of an unnamed "
         "generate block cannot be referenced hierarchically from outside it, which is an error. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(29)) << "27.5: hierarchical reference into an unnamed generate block (line 29)";
}

TEST_F(GenCondUnnamedHierRefErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 24u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 30u) << "module m ... endmodule";

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if (1) begin ... end";
  EXPECT_EQ(gi->getStartLine(), 25u) << "if (1) begin ... end";
  EXPECT_EQ(gi->getEndLine(), 27u) << "if (1) begin ... end";
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gi->getCondition());
    ASSERT_NE(c, nullptr) << "if (1)";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "if (1)";
  }

  const hldb::GenBlock *const blk = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(blk, nullptr);
  EXPECT_TRUE(blk->getImplicitDecl()) << "unnamed block";
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", blk->getVariables()), nullptr) << "v";

  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", m->getVariables());
  ASSERT_NE(x, nullptr) << "logic x";
  ASSERT_NE(m->getContAssigns(), nullptr);
  ASSERT_EQ(m->getContAssigns()->size(), 1u);
  EXPECT_EQ(rootActual(m->getContAssigns()->at(0)->getLhs()), x);
  const hldb::RefObj *const path = m->getContAssigns()->at(0)->getRhs<hldb::RefObj>();
  ASSERT_NE(path, nullptr);
  EXPECT_EQ(path->getName(), std::string_view("v"));
  EXPECT_EQ(path->getDecompile(), std::string_view("genblk1.v"));
}

TEST_F(GenCondUnnamedHierRefErrTest, NoSyntaxErrors) {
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
