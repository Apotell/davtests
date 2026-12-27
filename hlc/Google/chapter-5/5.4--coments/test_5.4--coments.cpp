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

// Validates the two comment forms of IEEE 1800-2023 Sec 5.4:
//   /* multi
//      line
//      comment
//    */
//   // single line comment
// and their lexical rules (lines 23-26):
//   23: /* outer /* inner */ logic after_nested;
//   24: /* a // inside a block comment */ logic after_block;
//   25: // a /* inside a line comment
//   26: logic after_line;
// Sec 5.4: "Block comments shall not be nested" -- the first */ ends the
// comment, so after_nested is declared. "The one-line comment token // shall
// not have any special meaning inside a block comment, and the block comment
// tokens /* and */ shall not have any special meaning inside a one-line
// comment" -- so after_block is declared after its block comment, and the /* on line 25
// does not start a comment that would hide line 26.
//
// HLDB structure:
//   Module name:empty -- no nets, no processes, no attributes; three
//   variables: after_nested, after_block, after_line

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

namespace hlc {

class Coments : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.4--coments.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Coments, ModuleExists) {
  ASSERT_NE(m_design->getAllModules(), nullptr);
  ASSERT_EQ(m_design->getAllModules()->size(), 1u);
  EXPECT_NE(hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules()), nullptr);
}

TEST_F(Coments, ModuleHasNoNets) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty()) << "empty module should have no nets";
}

TEST_F(Coments, ModuleHasNoProcesses) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty()) << "empty module should have no processes";
}

TEST_F(Coments, ModuleHasNoAttributes) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getAttributes() || m->getAttributes()->empty()) << "empty module should have no attributes";
}

// ----
// Sec 5.4: block comments do not nest. In "/* outer /* inner */", the first
// */ ends the comment; the inner /* is part of its text.
// ----
TEST_F(Coments, BlockCommentsDoNotNest) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("after_nested", m->getVariables());
  ASSERT_NE(v, nullptr) << "after_nested follows the first */ and must be declared";
  EXPECT_EQ(v->getStartLine(), 23u);
}

// ----
// Sec 5.4: // has no meaning inside a block comment.
// ----
TEST_F(Coments, LineCommentTokenInsideBlockCommentHasNoMeaning) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("after_block", m->getVariables());
  ASSERT_NE(v, nullptr) << "the // inside the block comment must not comment out the rest of line 24";
  EXPECT_EQ(v->getStartLine(), 24u);
}

// ----
// Sec 5.4: /* has no meaning inside a one-line comment.
// ----
TEST_F(Coments, BlockCommentTokenInsideLineCommentHasNoMeaning) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("empty", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("after_line", m->getVariables());
  ASSERT_NE(v, nullptr) << "the /* on line 25 must not start a block comment that hides line 26";
  EXPECT_EQ(v->getStartLine(), 26u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
