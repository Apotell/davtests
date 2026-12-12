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

// IEEE 1800-2023 Sec 27.5: "When nesting if-generate constructs, the else always belongs to the
// nearest if construct." The else on line 28 belongs to 'if (B)', which is directly nested (no
// begin-end) in 'if (A)'; the outer if has no else.
// Source: tests/Google/chapter-27/27.5--gen_if_dangling_else.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenIfDanglingElseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.5--gen_if_dangling_else.hlc"}); }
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
};

TEST_F(GenIfDanglingElseTest, OuterIfHasNoElse) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 31u) << "module m ... endmodule";

  expectParam(m->getParameters(), "A", "1", false);
  expectParam(m->getParameters(), "B", "0", false);
  const hldb::Any *const outer = genStmt<hldb::Any>("m", 0);
  ASSERT_NE(outer, nullptr);
  ASSERT_EQ(outer->getAnyType(), hldb::AnyType::GenIf) << "27.5: the outer if has no else";
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(outer);
  ASSERT_NE(gi, nullptr) << "if (A) ...";
  EXPECT_EQ(gi->getStartLine(), 24u) << "if (A) ...";
  EXPECT_EQ(gi->getEndLine(), 30u) << "if (A) ...";

  EXPECT_EQ(rootActual(gi->getCondition()), hldb::findByName<hldb::Parameter>("A", m->getParameters()));
}

TEST_F(GenIfDanglingElseTest, ElseBelongsToInnerIf) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr);
  const hldb::GenIfElse *const inner = gi->getStmt<hldb::GenIfElse>();
  ASSERT_NE(inner, nullptr) << "27.5: 'if (B) ... else ...' directly nested, owning the else";
  EXPECT_EQ(rootActual(inner->getCondition()), hldb::findByName<hldb::Parameter>("B", m->getParameters()));
  const hldb::GenBlock *const x = inner->getStmt<hldb::GenBlock>();
  ASSERT_NE(x, nullptr) << "x";
  EXPECT_EQ((x)->getName(), std::string_view("x"));
  ASSERT_NE(x, nullptr) << "begin : x ... end";
  EXPECT_EQ(x->getStartLine(), 25u) << "begin : x ... end";
  EXPECT_EQ(x->getEndLine(), 27u) << "begin : x ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("p", x->getVariables()), nullptr) << "p";

  const hldb::GenBlock *const y = inner->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(y, nullptr) << "y";
  EXPECT_EQ((y)->getName(), std::string_view("y"));
  ASSERT_NE(y, nullptr) << "else begin : y ... end";
  EXPECT_EQ(y->getStartLine(), 28u) << "else begin : y ... end";
  EXPECT_EQ(y->getEndLine(), 30u) << "else begin : y ... end";
  EXPECT_NE(hldb::findByName<hldb::Variable>("q", y->getVariables()), nullptr) << "q";
}

TEST_F(GenIfDanglingElseTest, CompilesWithoutErrors) {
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
