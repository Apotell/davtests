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

// IEEE 1800-2023 Sec 7.12: "specifying an iterator_argument without also specifying a with clause
// shall be illegal". Sec 7.12.1: for the array locator methods "the with clause is mandatory".
// Sec 7.12.5: map() requires a with clause. The calls with a with clause, A.sum and IA.unique are
// legal. Sec 7.12.2: a with clause on reverse() or shuffle() is a compiler error, and the ordering
// methods do not apply to associative arrays.
// Arguments: missing_with_clause.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/tf_call.h>

#include <gtest/gtest.h>

namespace hlc {

class MissingWithClauseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "missing_with_clause.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MissingWithClauseTest, ReportsLocatorWithIteratorArgument) {
  EXPECT_NE(findEvent(EventType::MissingWithClause, "find", 23, 10), nullptr)
      << "find() always needs a with clause";
}

TEST_F(MissingWithClauseTest, ReportsLocatorWithoutParentheses) {
  EXPECT_NE(findEvent(EventType::MissingWithClause, "find_index", 24, 10), nullptr)
      << "find_index needs a with clause";
}

TEST_F(MissingWithClauseTest, ReportsMap) {
  EXPECT_NE(findEvent(EventType::MissingWithClause, "map", 25, 9), nullptr) << "map() needs a with clause";
}

TEST_F(MissingWithClauseTest, ReportsIteratorArgumentWithoutWith) {
  EXPECT_NE(findEvent(EventType::MissingWithClause, "sum", 26, 9), nullptr)
      << "an iterator argument needs a with clause";
}

// Lines 27-32 are legal: each call binds to its built-in array method.
TEST_F(MissingWithClauseTest, LegalCallsBindToTheBuiltinMethods) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const begin = init->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_GE(begin->getStmts()->size(), 10u);
  const char *const names[6] = {"find", "find", "map", "sum", "sum", "unique"};
  for (uint32_t i = 4; i < 10u; ++i) {
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(i));
    ASSERT_NE(assign, nullptr) << "statement " << i;
    const hldb::TFCall *const call = assign->getRhs<hldb::TFCall>();
    ASSERT_NE(call, nullptr) << "statement " << i;
    EXPECT_EQ(call->getName(), std::string_view(names[i - 4]));
    EXPECT_NE(call->getTaskFunc(), nullptr) << names[i - 4] << " is a built-in array method";
  }
}

TEST_F(MissingWithClauseTest, ReportsWithClauseOnReverseAndShuffle) {
  EXPECT_NE(findEvent(EventType::IllegalWithClause, "reverse", 33, 5), nullptr)
      << "a with clause on reverse() is a compiler error";
  EXPECT_NE(findEvent(EventType::IllegalWithClause, "shuffle", 34, 5), nullptr)
      << "a with clause on shuffle() is a compiler error";
}

TEST_F(MissingWithClauseTest, ReportsOrderingMethodOnAssociativeArray) {
  EXPECT_NE(findEvent(EventType::NoMethodForType, "IA", 35, 5), nullptr)
      << "the ordering methods do not apply to associative arrays";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
