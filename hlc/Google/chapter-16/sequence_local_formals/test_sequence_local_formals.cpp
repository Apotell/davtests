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

// IEEE 1800-2023 Sec 16.8.2: in "local inout int a, b, int c", b is written with neither local, a
// direction nor a type, so it is a local inout formal like a; c has its own type and is not local.
// Sec 37.53 detail 4: a local variable formal has its direction, any other formal vpiNoDirection.
// Sec 16.10: the match items a = a + 1 and b = b + c assign the local formals (line 20).
// Arguments: sequence_local_formals.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/seq_formal_decl.h>
#include <hldb/sequence_decl.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class SequenceLocalFormalsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sequence_local_formals.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SequenceLocalFormalsTest, LocalDirectionCarriesToFollowingFormal) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::SequenceDecl *const s = hldb::findByName<hldb::SequenceDecl>("s", m->getSequenceDecls());
  ASSERT_NE(s, nullptr);
  ASSERT_NE(s->getSeqFormalDecls(), nullptr);
  ASSERT_EQ(s->getSeqFormalDecls()->size(), 3u);

  const hldb::SeqFormalDecl *const a = hldb::findByName<hldb::SeqFormalDecl>("a", s->getSeqFormalDecls());
  const hldb::SeqFormalDecl *const b = hldb::findByName<hldb::SeqFormalDecl>("b", s->getSeqFormalDecls());
  const hldb::SeqFormalDecl *const c = hldb::findByName<hldb::SeqFormalDecl>("c", s->getSeqFormalDecls());
  ASSERT_NE(a, nullptr);
  ASSERT_NE(b, nullptr);
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(a->getDirection(), vpiInout);
  EXPECT_EQ(b->getDirection(), vpiInout);
  EXPECT_EQ(c->getDirection(), vpiNoDirection);
}

TEST_F(SequenceLocalFormalsTest, CompilesWithoutErrors) {
  // Assigning a local variable formal in a match item is legal (Sec 16.10).
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}