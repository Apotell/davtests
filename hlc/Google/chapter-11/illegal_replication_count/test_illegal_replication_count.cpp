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

// IEEE 1800-2023 Sec 11.4.12.1: the multiplier of a replication is "a non-negative, non-x, and
// non-z constant expression"; {1'bz{1'b0}} and {1'bx{1'b0}} are given as illegal. {4{2'b01}} and
// {P{4'h3}} are legal.
// Arguments: illegal_replication_count.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalReplicationCountTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_replication_count.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The right-hand side of statement 'index' of module concatenations.
  template <typename T>
  static const T *getRhs(size_t index) {
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>("concatenations", m_design->getAllModules());
    if ((module == nullptr) || (module->getProcesses() == nullptr)) return nullptr;
    const hldb::Begin *const block = module->getProcesses()->front()->getStmt<hldb::Begin>();
    if ((block == nullptr) || (block->getStmts() == nullptr) || (index >= block->getStmts()->size())) return nullptr;
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(index));
    return (assignment == nullptr) ? nullptr : assignment->getRhs<T>();
  }
};

TEST_F(IllegalReplicationCountTest, ReportsZMultiplier) {
  EXPECT_NE(findEvent(EventType::IllegalReplicationCount, "1'bz", 22, 15), nullptr)
      << "the multiplier is z";
}

TEST_F(IllegalReplicationCountTest, ReportsXMultiplier) {
  EXPECT_NE(findEvent(EventType::IllegalReplicationCount, "1'bx", 23, 15), nullptr)
      << "the multiplier is x";
}

TEST_F(IllegalReplicationCountTest, ReportsNegativeMultiplier) {
  EXPECT_NE(findEvent(EventType::IllegalReplicationCount, "-1", 24, 15), nullptr)
      << "the multiplier is negative";
}

// IEEE 1800-2023 Sec 11.4.12.1: only a string replication can have a multiplier that is not constant
// (Sec 11.4.12.2).
TEST_F(IllegalReplicationCountTest, ReportsNonConstantMultiplier) {
  GTEST_SKIP() << "HLC accepts 'int n; logic [3:0] a; ... b = {n{a}};'; it should be an error per IEEE 1800-2023 Sec "
                  "11.4.12.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalReplicationCount, 40), nullptr);
}

// IEEE 1800-2023 Sec 11.4.12.1: a zero replication "shall appear only within a concatenation in which
// at least one of the operands of the concatenation has a positive size". {{0{a}}, b} is legal.
TEST_F(IllegalReplicationCountTest, ReportsZeroReplicationOnItsOwn) {
  GTEST_SKIP() << "HLC accepts 'b = {0{a}};' and 'b = {{{0{a}}}, b};'; both should be an error per IEEE 1800-2023 Sec "
                  "11.4.12.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalReplicationCount, 43), nullptr) << "{0{a}}";
  EXPECT_NE(findEvent(EventType::IllegalReplicationCount, 44), nullptr) << "{{0{a}}} inside a concatenation";
}

// IEEE 1800-2023 Sec 11.4.12: "Unsized constant numbers shall not be allowed in concatenations."
TEST_F(IllegalReplicationCountTest, ReportsUnsizedConstantInConcatenation) {
  GTEST_SKIP() << "HLC accepts 'b = {1, a};' and 'b = {a, 'd1};'; both should be an error per IEEE 1800-2023 Sec "
                  "11.4.12. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalOperandType, 41), nullptr) << "1 has no size";
  EXPECT_NE(findEvent(EventType::IllegalOperandType, 42), nullptr) << "'d1 has no size";
}

// IEEE 1800-2023 Sec 11.4.12: bits of a concatenation "can be selected as if the concatenation were a
// packed array".
TEST_F(IllegalReplicationCountTest, SelectOfConcatenationKeepsTheConcatenation) {
  const hldb::BitSelect *const bit = getRhs<hldb::BitSelect>(0);
  ASSERT_NE(bit, nullptr) << "{a, b}[3]";
  const hldb::Operation *const pair = bit->getPrefix<hldb::Operation>();
  ASSERT_NE(pair, nullptr);
  EXPECT_EQ(pair->getOpType(), vpiConcatOp);
  EXPECT_EQ(pair->getDecompile(), "{a, b}");
  ASSERT_NE(bit->getIndex(), nullptr);
  EXPECT_EQ(bit->getIndex()->getDecompile(), "3");

  const hldb::PartSelect *const part = getRhs<hldb::PartSelect>(1);
  ASSERT_NE(part, nullptr) << "{a + b}[3:0]";
  const hldb::Operation *const sum = part->getPrefix<hldb::Operation>();
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->getOpType(), vpiConcatOp);
  EXPECT_EQ(sum->getDecompile(), "{a + b}");
  ASSERT_NE(part->getRange(), nullptr);
  EXPECT_EQ(part->getRange()->getLeftExpr()->getDecompile(), "3");
  EXPECT_EQ(part->getRange()->getRightExpr()->getDecompile(), "0");
}

// IEEE 1800-2023 Sec 11.4.12.2: "In the case of string replication, a non-constant multiplier is allowed."
TEST_F(IllegalReplicationCountTest, StringReplicationTakesVariableMultiplier) {
  const hldb::Operation *const replication = getRhs<hldb::Operation>(2);
  ASSERT_NE(replication, nullptr) << "{n{\"boo \"}}";
  EXPECT_EQ(replication->getOpType(), vpiMultiConcatOp);
  ASSERT_NE(replication->getOperands(), nullptr);
  ASSERT_EQ(replication->getOperands()->size(), 2u);
  const hldb::RefObj *const multiplier = any_cast<hldb::RefObj>(replication->getOperands()->at(0));
  ASSERT_NE(multiplier, nullptr);
  EXPECT_EQ(multiplier->getName(), "n");
  EXPECT_NE(multiplier->getActual<hldb::Variable>(), nullptr) << "the multiplier is the variable n";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
