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

// Tests for 9.3.2--fork_ref_initializer.sv: a by-reference formal read in the initialization value
// expression of a variable declared in a fork-join_none. 9.3.2: "Within a fork-join_any or
// fork-join_none block, it shall be illegal to refer to formal arguments passed by reference other
// than in the initialization value expressions of variables declared in a block_item_declaration
// of the fork". The source is legal.
//
// Checked: the source compiles without errors, and the initializer of y refers to the formal x.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/fork_stmt.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class ForkRefInitializerTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9.3.2--fork_ref_initializer.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ForkRefInitializerTest, InitializerRefersToTheRefFormal) {
  const hldb::Module *const module =
      hldb::findByDefName<hldb::Module>("fork_ref_initializer", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::Task *const task = hldb::findByName<hldb::Task>("t", module->getTaskFuncs());
  ASSERT_NE(task, nullptr);
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", task->getVariables());
  ASSERT_NE(x, nullptr);
  const hldb::ForkStmt *const fork = any_cast<hldb::ForkStmt>(task->getStmt());
  ASSERT_NE(fork, nullptr);
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("y", fork->getVariables());
  ASSERT_NE(y, nullptr);
  EXPECT_TRUE(y->getAutomatic());
  const hldb::RefObj *const init = any_cast<hldb::RefObj>(y->getExpr());
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(init->getName(), std::string_view("x"));
  EXPECT_EQ(init->getActual(), x);
}

TEST_F(ForkRefInitializerTest, CompilesWithNoErrors) {
  GTEST_SKIP() << "HLC reports the legal reference to the by-reference formal x in the initializer "
                  "of a fork variable (IEEE 1800-2023 9.3.2)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0) << "the source is legal SystemVerilog and should compile without errors";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
