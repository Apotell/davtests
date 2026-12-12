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

// IEEE 1800-2023 Sec 27.6: "If such a name would conflict with an explicitly declared name, then
// leading zeros are added in front of the number until the name does not conflict." genblk1 and
// genblk01 are both declared, so the unnamed block of the first generate construct is named
// genblk001. The name belongs to the elaborated generate block instance.
// Source: tests/Google/chapter-27/27.6--gen_external_names_two_zeros.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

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

class GenExternalNamesTwoZerosTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.6--gen_external_names_two_zeros.hlc"}); }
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

  static constexpr const char *kElab =
      "HLC builds the definition model only (no elaborated hierarchy); this check needs the elaborated model.";
};

TEST_F(GenExternalNamesTwoZerosTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("top");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module top ... endmodule";
  EXPECT_EQ(m->getStartLine(), 23u) << "module top ... endmodule";
  EXPECT_EQ(m->getEndLine(), 27u) << "module top ... endmodule";

  EXPECT_NE(hldb::findByName<hldb::Variable>("genblk1", m->getVariables()), nullptr) << "logic genblk1";
  EXPECT_NE(hldb::findByName<hldb::Variable>("genblk01", m->getVariables()), nullptr) << "logic genblk01";
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("top", 0);
  ASSERT_NE(gi, nullptr) << "if (1) logic a;";
  EXPECT_EQ(gi->getStartLine(), 26u) << "if (1) logic a;";
  EXPECT_EQ(gi->getEndLine(), 26u) << "if (1) logic a;";
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gi->getCondition());
    ASSERT_NE(c, nullptr) << "if (1)";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "if (1)";
  }

  const hldb::GenBlock *const blk = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(blk, nullptr);
  EXPECT_TRUE(blk->getImplicitDecl());
  EXPECT_NE(hldb::findByName<hldb::Variable>("a", blk->getVariables()), nullptr) << "a";
}

TEST_F(GenExternalNamesTwoZerosTest, ExternalNameIsGenblk001) {
  if (!m_design->getElaborated()) GTEST_SKIP() << "Sec 27.6 names the generate block instances. " << kElab;
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("top", 0);
  ASSERT_NE(gi, nullptr);
  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(gi->getStmt<hldb::GenBlock>()->getName(), std::string_view("genblk001"));
}

TEST_F(GenExternalNamesTwoZerosTest, CompilesWithoutErrors) {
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
