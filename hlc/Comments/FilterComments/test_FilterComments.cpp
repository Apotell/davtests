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

// Tests for tests/Comments/top.sv, inc.svh, other.sv and more.sv compiled with -filtercomments.
//
// -filtercomments removes the comments from the preprocessed text: the model holds no comment, in
// the compiled text or in a macro's text (Sec 22.5.1), and no construct lists one. The design is
// otherwise the same.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Database.h>
#include <hldb/Utils.h>
#include <hldb/comment.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/source_file.h>
#include <hldb/variable.h>

namespace hlc {
class FilterCommentsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "FilterComments.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FilterCommentsTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(FilterCommentsTest, NoCommentIsModeled) {
  EXPECT_TRUE(m_session->getDatabase().getObjects<hldb::Comment>().empty());
}

TEST_F(FilterCommentsTest, NoConstructListsAComment) {
  for (const auto &[type, factory] : m_session->getDatabase().getFactories()) {
    for (const hldb::Any *const object : factory->getObjects()) {
      const hldb::CommentCollection *const comments = object->getComments();
      EXPECT_TRUE((comments == nullptr) || comments->empty()) << object->getName();
    }
  }
}

// What follows a comment on its line is still compiled: `/* a // inside a block comment */ logic
// in_block;` declares in_block.
TEST_F(FilterCommentsTest, CodeAfterACommentIsCompiled) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("more", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("in_block", module->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("in_line", module->getVariables()), nullptr);
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
