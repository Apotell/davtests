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

// IEEE 1800-2023 Sec 24.6, Syntax 24-2: anonymous_program_item ::= ... | ; -- an empty item is legal.
// The empty items around function one (line 26) add nothing; one belongs to package pkg, as if
// declared there.
// Source: tests/Google/chapter-24/24.6--anonymous_program_empty_items.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class AnonymousProgramEmptyItemsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_empty_items.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AnonymousProgramEmptyItemsTest, FunctionBelongsToPackage) {
  const hldb::Package *const pkg = hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  ASSERT_NE(pkg, nullptr) << "package pkg not found";
  ASSERT_NE(pkg->getTaskFuncs(), nullptr);
  EXPECT_EQ(pkg->getTaskFuncs()->size(), 1u) << "the empty items declare nothing";
  const hldb::Function *const one = hldb::findByName<hldb::Function>("one", pkg->getTaskFuncs());
  ASSERT_NE(one, nullptr) << "24.6: function one is in the name space of package pkg";
  EXPECT_EQ(one->getParent(), pkg);
  EXPECT_EQ(one->getStartLine(), 26u);
  EXPECT_TRUE(one->getAnonymousProgram()) << "24.6: one is declared in an anonymous program";
}

TEST_F(AnonymousProgramEmptyItemsTest, NoErrors) {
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
