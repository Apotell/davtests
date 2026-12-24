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

// Tests for PatternPredicate/dut.sv.
//
// IEEE 1800-2023 Sec 12.6.2: "The predicate in an if-else statement can be a series of clauses separated
// with the &&& operator. Each clause is either an expression ... or has the form: expression matches
// pattern." The predicate of a conditional operator has the same form (Sec 11.4.11, 12.6.3). HLDB holds the
// clauses as the operands of one vpiLogAndOp operation, each clause whole: `v matches p &&& a` is
// (v matches p) and a, not v matched against (p and a).
//
// Sec 11.9: `tagged Valid Valid` makes a value of member Valid from the variable of the same name.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/if_stmt.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/tagged_pattern.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class PatternPredicateTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PatternPredicate.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The n-th statement of the module's only initial block.
  template <typename T>
  static const T *getStmt(size_t index) {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    if ((top == nullptr) || (top->getProcesses() == nullptr) || top->getProcesses()->empty()) return nullptr;
    const hldb::Initial *const initial = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    const hldb::Begin *const body = (initial == nullptr) ? nullptr : initial->getStmt<hldb::Begin>();
    if ((body == nullptr) || (body->getStmts() == nullptr) || (index >= body->getStmts()->size())) return nullptr;
    return any_cast<T>(body->getStmts()->at(index));
  }

  static void checkMatchesValid(const hldb::Any *clause) {
    const hldb::Operation *const match = any_cast<hldb::Operation>(clause);
    ASSERT_NE(match, nullptr);
    EXPECT_EQ(match->getOpType(), vpiMatchesOp);
    ASSERT_NE(match->getOperands(), nullptr);
    ASSERT_EQ(match->getOperands()->size(), 2u);
    const hldb::RefObj *const value = any_cast<hldb::RefObj>(match->getOperands()->at(0));
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(value->getName(), std::string_view("v"));
    const hldb::TaggedPattern *const pattern = any_cast<hldb::TaggedPattern>(match->getOperands()->at(1));
    ASSERT_NE(pattern, nullptr);
    EXPECT_EQ(pattern->getName(), std::string_view("Valid"));
  }

  static void checkReference(const hldb::Any *clause, std::string_view name) {
    const hldb::RefObj *const reference = any_cast<hldb::RefObj>(clause);
    ASSERT_NE(reference, nullptr);
    EXPECT_EQ(reference->getName(), name);
    ASSERT_NE(reference->getActual(), nullptr);
    EXPECT_EQ(reference->getActual()->getAnyType(), hldb::AnyType::Variable);
  }
};

TEST_F(PatternPredicateTest, ConditionalOperatorKeepsTheMatchAsOneClause) {
  const hldb::Assignment *const assignment = getStmt<hldb::Assignment>(0);
  ASSERT_NE(assignment, nullptr);
  const hldb::Operation *const conditional = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(conditional, nullptr);
  EXPECT_EQ(conditional->getOpType(), vpiConditionOp);
  ASSERT_NE(conditional->getOperands(), nullptr);
  ASSERT_EQ(conditional->getOperands()->size(), 3u);

  const hldb::Operation *const predicate = any_cast<hldb::Operation>(conditional->getOperands()->at(0));
  ASSERT_NE(predicate, nullptr);
  EXPECT_EQ(predicate->getOpType(), vpiLogAndOp);
  EXPECT_EQ(predicate->getDecompile(), std::string_view("v matches tagged Valid .n &&& a"));
  ASSERT_NE(predicate->getOperands(), nullptr);
  ASSERT_EQ(predicate->getOperands()->size(), 2u);
  checkMatchesValid(predicate->getOperands()->at(0));
  checkReference(predicate->getOperands()->at(1), "a");
}

TEST_F(PatternPredicateTest, IfKeepsEveryClause) {
  const hldb::IfStmt *const ifStmt = getStmt<hldb::IfStmt>(1);
  ASSERT_NE(ifStmt, nullptr);
  const hldb::Operation *const predicate = ifStmt->getCondition<hldb::Operation>();
  ASSERT_NE(predicate, nullptr);
  EXPECT_EQ(predicate->getOpType(), vpiLogAndOp);
  EXPECT_EQ(predicate->getDecompile(), std::string_view("v matches tagged Valid .n &&& n > 0 &&& b"));
  ASSERT_NE(predicate->getOperands(), nullptr);
  ASSERT_EQ(predicate->getOperands()->size(), 3u);
  checkMatchesValid(predicate->getOperands()->at(0));
  const hldb::Operation *const compare = any_cast<hldb::Operation>(predicate->getOperands()->at(1));
  ASSERT_NE(compare, nullptr);
  EXPECT_EQ(compare->getOpType(), vpiGtOp);
  checkReference(predicate->getOperands()->at(2), "b");
}

TEST_F(PatternPredicateTest, IfWithoutPatternKeepsEveryClause) {
  const hldb::IfStmt *const ifStmt = getStmt<hldb::IfStmt>(2);
  ASSERT_NE(ifStmt, nullptr);
  const hldb::Operation *const predicate = ifStmt->getCondition<hldb::Operation>();
  ASSERT_NE(predicate, nullptr);
  EXPECT_EQ(predicate->getOpType(), vpiLogAndOp);
  ASSERT_NE(predicate->getOperands(), nullptr);
  ASSERT_EQ(predicate->getOperands()->size(), 2u);
  checkReference(predicate->getOperands()->at(0), "a");
  checkReference(predicate->getOperands()->at(1), "b");
}

TEST_F(PatternPredicateTest, TaggedValueNamedAsItsMember) {
  const hldb::Assignment *const assignment = getStmt<hldb::Assignment>(3);
  ASSERT_NE(assignment, nullptr);
  const hldb::TaggedPattern *const tagged = assignment->getRhs<hldb::TaggedPattern>();
  ASSERT_NE(tagged, nullptr);
  EXPECT_EQ(tagged->getName(), std::string_view("Valid"));
  checkReference(tagged->getPattern(), "Valid");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
