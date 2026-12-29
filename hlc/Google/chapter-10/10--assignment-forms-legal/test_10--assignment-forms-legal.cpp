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

// Tests for 10--assignment-forms-legal.sv: legal forms of Clause 10 that are decided by the source
// alone.
//
// Checked: the file compiles without errors, and
//   - 10.2: a delay with a time unit before a statement, as an intra-assignment delay of a blocking
//     and of a nonblocking assignment, and on a continuous assignment is a time constant
//   - 10.4.2: "<=" inside an expression is the relational operator, not a nonblocking assignment
//   - 10.9.2: structure assignment patterns by position, by member name and with default
//   - 10.9.1: a replication per dimension, and an index key with a type key
//   - 10.10, 10.10.2: unpacked array concatenations of elements, of arrays, to a queue, and braces
//     with a string array target
//   - 10.11: an alias of a concatenation of part-selects to a net (the byte_swap example)
//
// NOT CHECKED: the values these assignments produce (simulation).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/alias_stmt.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/tagged_pattern.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class AssignmentFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "10--assignment-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static void collectAssignments(const hldb::Any *stmt, std::vector<const hldb::Assignment *> &out) {
    if (stmt == nullptr) return;
    if (stmt->getAnyType() == hldb::AnyType::Assignment) {
      out.emplace_back(static_cast<const hldb::Assignment *>(stmt));
    } else if (stmt->getAnyType() == hldb::AnyType::Begin) {
      const hldb::Begin *const begin = static_cast<const hldb::Begin *>(stmt);
      if (begin->getStmts() != nullptr) {
        for (const hldb::Any *child : *begin->getStmts()) collectAssignments(child, out);
      }
    } else if (stmt->getAnyType() == hldb::AnyType::DelayControl) {
      collectAssignments(static_cast<const hldb::DelayControl *>(stmt)->getStmt(), out);
    }
  }

  // Every procedural assignment of module top to the variable 'name', in source order.
  static std::vector<const hldb::Assignment *> getAssignments(std::string_view name) {
    std::vector<const hldb::Assignment *> all;
    const hldb::Module *const top = getModule("top");
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return all;
    for (const hldb::Process *process : *top->getProcesses()) collectAssignments(process->getStmt(), all);
    std::vector<const hldb::Assignment *> result;
    for (const hldb::Assignment *assignment : all) {
      const hldb::RefObj *const lhs = assignment->getLhs<hldb::RefObj>();
      if ((lhs != nullptr) && (lhs->getName() == name)) result.emplace_back(assignment);
    }
    return result;
  }

  // The right-hand side of the only assignment to 'name', as an operation.
  static const hldb::Operation *getOnlyRhs(std::string_view name) {
    const std::vector<const hldb::Assignment *> assignments = getAssignments(name);
    if (assignments.size() != 1u) return nullptr;
    return assignments[0]->getRhs<hldb::Operation>();
  }

  static void expectTimeConstant(const hldb::Expr *delay, std::string_view text) {
    ASSERT_NE(delay, nullptr) << text;
    ASSERT_EQ(delay->getAnyType(), hldb::AnyType::Constant) << text;
    const hldb::Constant *const constant = static_cast<const hldb::Constant *>(delay);
    EXPECT_EQ(constant->getConstType(), vpiTimeConst) << text;
    EXPECT_EQ(constant->getDecompile(), text);
  }
};

TEST_F(AssignmentFormsLegalTest, CompilesWithoutErrors) {
  ASSERT_NE(getModule("top"), nullptr);
  ASSERT_NE(getModule("alias_ok"), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(AssignmentFormsLegalTest, DelaysWithATimeUnit) {
  // 10.2: "SystemVerilog also allows a time unit to be specified in the assignment statement".
  const std::vector<const hldb::Assignment *> assignments = getAssignments("r");
  ASSERT_EQ(assignments.size(), 3u);
  // #1ns r = a;
  ASSERT_NE(assignments[0]->getParent(), nullptr);
  ASSERT_EQ(assignments[0]->getParent()->getAnyType(), hldb::AnyType::DelayControl);
  const hldb::DelayControl *const before = static_cast<const hldb::DelayControl *>(assignments[0]->getParent());
  expectTimeConstant(before->getDelay(), "1ns");
  EXPECT_TRUE(assignments[0]->getBlocking());
  // r = #1ns a;
  EXPECT_TRUE(assignments[1]->getBlocking());
  ASSERT_NE(assignments[1]->getDelayControl(), nullptr);
  expectTimeConstant(assignments[1]->getDelayControl()->getDelay(), "1ns");
  // r <= #1ns a;
  EXPECT_FALSE(assignments[2]->getBlocking());
  ASSERT_NE(assignments[2]->getDelayControl(), nullptr);
  expectTimeConstant(assignments[2]->getDelayControl()->getDelay(), "1ns");
  // assign #2.5ns sum = a;
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = top->getContAssigns()->front();
  ASSERT_NE(ca->getLhs<hldb::RefObj>(), nullptr);
  EXPECT_EQ(ca->getLhs<hldb::RefObj>()->getName(), std::string_view("sum"));
  expectTimeConstant(ca->getDelay(), "2.5ns");
}

TEST_F(AssignmentFormsLegalTest, LessOrEqualInAnExpressionIsRelational) {
  // 10.4.2: "When <= is used in an expression, it shall be interpreted as a relational operator".
  const std::vector<const hldb::Assignment *> assignments = getAssignments("le");
  ASSERT_EQ(assignments.size(), 1u);
  EXPECT_TRUE(assignments[0]->getBlocking());
  const hldb::Operation *const op = assignments[0]->getRhs<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiLeOp);
  ASSERT_NE(op->getOperands(), nullptr);
  EXPECT_EQ(op->getOperands()->size(), 2u);
}

TEST_F(AssignmentFormsLegalTest, StructurePatternsByPositionNameAndDefault) {
  // 10.9.2: s1 = '{1, 2+k}; // by position, s1 = '{x:2, y:3+k}; // by name, s1 = '{default:2};
  const hldb::Operation *const pos = getOnlyRhs("s_pos");
  ASSERT_NE(pos, nullptr);
  EXPECT_EQ(pos->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(pos->getOperands(), nullptr);
  ASSERT_EQ(pos->getOperands()->size(), 2u);
  EXPECT_EQ(pos->getOperands()->at(0)->getAnyType(), hldb::AnyType::Constant);
  EXPECT_EQ(pos->getOperands()->at(1)->getAnyType(), hldb::AnyType::Constant);

  const hldb::Operation *const byName = getOnlyRhs("s_name");
  ASSERT_NE(byName, nullptr);
  EXPECT_EQ(byName->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(byName->getOperands(), nullptr);
  ASSERT_EQ(byName->getOperands()->size(), 2u);
  const char *const members[2] = {"y", "x"};
  for (uint32_t i = 0; i < 2u; ++i) {
    ASSERT_EQ(byName->getOperands()->at(i)->getAnyType(), hldb::AnyType::TaggedPattern) << members[i];
    const hldb::TaggedPattern *const tp = static_cast<const hldb::TaggedPattern *>(byName->getOperands()->at(i));
    ASSERT_NE(tp->getTag<hldb::RefObj>(), nullptr) << members[i];
    EXPECT_EQ(tp->getTag<hldb::RefObj>()->getName(), std::string_view(members[i]));
    EXPECT_NE(tp->getPattern<hldb::Constant>(), nullptr) << members[i];
  }

  const hldb::Operation *const def = getOnlyRhs("s_def");
  ASSERT_NE(def, nullptr);
  EXPECT_EQ(def->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(def->getOperands(), nullptr);
  ASSERT_EQ(def->getOperands()->size(), 1u);
  ASSERT_EQ(def->getOperands()->at(0)->getAnyType(), hldb::AnyType::TaggedPattern);
  const hldb::TaggedPattern *const dtp = static_cast<const hldb::TaggedPattern *>(def->getOperands()->at(0));
  ASSERT_NE(dtp->getPattern<hldb::Constant>(), nullptr);
  EXPECT_EQ(dtp->getPattern<hldb::Constant>()->getDecompile(), std::string_view("2"));
}

TEST_F(AssignmentFormsLegalTest, ReplicationRepresentsOneDimension) {
  // 10.9.1: "Each replication shall represent an entire single dimension."
  // int n[1:2][1:3] = '{2{'{3{5}}}};
  const hldb::Variable *const n = hldb::findByName<hldb::Variable>("n", getModule("top")->getVariables());
  ASSERT_NE(n, nullptr);
  const hldb::Operation *const outer = n->getExpr<hldb::Operation>();
  ASSERT_NE(outer, nullptr);
  EXPECT_EQ(outer->getOpType(), vpiMultiAssignmentPatternOp);
  ASSERT_NE(outer->getOperands(), nullptr);
  ASSERT_EQ(outer->getOperands()->size(), 2u);
  ASSERT_EQ(outer->getOperands()->at(0)->getAnyType(), hldb::AnyType::Constant);
  EXPECT_EQ(static_cast<const hldb::Constant *>(outer->getOperands()->at(0))->getDecompile(), std::string_view("2"));
  ASSERT_EQ(outer->getOperands()->at(1)->getAnyType(), hldb::AnyType::Operation);
  const hldb::Operation *const inner = static_cast<const hldb::Operation *>(outer->getOperands()->at(1));
  EXPECT_EQ(inner->getOpType(), vpiMultiAssignmentPatternOp);
  ASSERT_NE(inner->getOperands(), nullptr);
  ASSERT_EQ(inner->getOperands()->size(), 2u);
  ASSERT_EQ(inner->getOperands()->at(0)->getAnyType(), hldb::AnyType::Constant);
  EXPECT_EQ(static_cast<const hldb::Constant *>(inner->getOperands()->at(0))->getDecompile(), std::string_view("3"));
}

TEST_F(AssignmentFormsLegalTest, IndexKeyAndTypeKey) {
  // 10.9.1: index:value and type:value keys. int ik[4] = '{1: 7, int: 1};
  const hldb::Variable *const ik = hldb::findByName<hldb::Variable>("ik", getModule("top")->getVariables());
  ASSERT_NE(ik, nullptr);
  const hldb::Operation *const op = ik->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  ASSERT_EQ(op->getOperands()->at(0)->getAnyType(), hldb::AnyType::TaggedPattern);
  const hldb::TaggedPattern *const index = static_cast<const hldb::TaggedPattern *>(op->getOperands()->at(0));
  ASSERT_NE(index->getTag<hldb::Constant>(), nullptr);
  EXPECT_EQ(index->getTag<hldb::Constant>()->getDecompile(), std::string_view("1"));
  ASSERT_NE(index->getPattern<hldb::Constant>(), nullptr);
  EXPECT_EQ(index->getPattern<hldb::Constant>()->getDecompile(), std::string_view("7"));
  ASSERT_EQ(op->getOperands()->at(1)->getAnyType(), hldb::AnyType::TaggedPattern);
  const hldb::TaggedPattern *const type = static_cast<const hldb::TaggedPattern *>(op->getOperands()->at(1));
  const hldb::RefTypespec *const key = type->getTag<hldb::RefTypespec>();
  ASSERT_NE(key, nullptr) << "the type key int is a type reference";
  ASSERT_NE(key->getActual(), nullptr);
  EXPECT_EQ(key->getActual()->getAnyType(), hldb::AnyType::IntTypespec);
  ASSERT_NE(type->getPattern<hldb::Constant>(), nullptr);
  EXPECT_EQ(type->getPattern<hldb::Constant>()->getDecompile(), std::string_view("1"));
}

TEST_F(AssignmentFormsLegalTest, UnpackedArrayConcatenations) {
  // 10.10.1: A3 = {1, 2, 3}; A9 = {A3, 4, 5, A3, 6}; 7.10.4: q = { q, 6 };
  const hldb::Operation *const a3 = getOnlyRhs("A3");
  ASSERT_NE(a3, nullptr);
  EXPECT_EQ(a3->getOpType(), vpiConcatOp);
  ASSERT_NE(a3->getOperands(), nullptr);
  EXPECT_EQ(a3->getOperands()->size(), 3u);

  const hldb::Operation *const a9 = getOnlyRhs("A9");
  ASSERT_NE(a9, nullptr);
  EXPECT_EQ(a9->getOpType(), vpiConcatOp);
  ASSERT_NE(a9->getOperands(), nullptr);
  ASSERT_EQ(a9->getOperands()->size(), 5u);
  for (uint32_t i : {0u, 3u}) {
    ASSERT_EQ(a9->getOperands()->at(i)->getAnyType(), hldb::AnyType::RefObj) << i;
    const hldb::RefObj *const item = static_cast<const hldb::RefObj *>(a9->getOperands()->at(i));
    EXPECT_EQ(item->getName(), std::string_view("A3"));
    ASSERT_NE(item->getActual(), nullptr);
    EXPECT_EQ(item->getActual()->getAnyType(), hldb::AnyType::Variable);
  }

  const hldb::Operation *const qi = getOnlyRhs("qi");
  ASSERT_NE(qi, nullptr);
  EXPECT_EQ(qi->getOpType(), vpiConcatOp);
  ASSERT_NE(qi->getOperands(), nullptr);
  ASSERT_EQ(qi->getOperands()->size(), 2u);
  ASSERT_EQ(qi->getOperands()->at(0)->getAnyType(), hldb::AnyType::RefObj);
  EXPECT_EQ(static_cast<const hldb::RefObj *>(qi->getOperands()->at(0))->getName(), std::string_view("qi"));
}

TEST_F(AssignmentFormsLegalTest, BracesWithAnUnpackedTargetAreAnArrayConcatenation) {
  // 10.10.2: SA = {hello, " world"}; // array concatenation: SA[0]="hello", SA[1]=" world"
  const hldb::Operation *const sa = getOnlyRhs("SA");
  ASSERT_NE(sa, nullptr);
  EXPECT_EQ(sa->getOpType(), vpiConcatOp);
  ASSERT_NE(sa->getOperands(), nullptr);
  ASSERT_EQ(sa->getOperands()->size(), 2u);
  ASSERT_EQ(sa->getOperands()->at(0)->getAnyType(), hldb::AnyType::RefObj);
  EXPECT_EQ(static_cast<const hldb::RefObj *>(sa->getOperands()->at(0))->getName(), std::string_view("hello"));
  ASSERT_EQ(sa->getOperands()->at(1)->getAnyType(), hldb::AnyType::Constant);
  EXPECT_EQ(static_cast<const hldb::Constant *>(sa->getOperands()->at(1))->getConstType(), vpiStringConst);
}

TEST_F(AssignmentFormsLegalTest, AliasOfConcatenatedPartSelects) {
  // 10.11: alias {A[7:0],A[15:8],A[23:16],A[31:24]} = B;
  const hldb::Module *const m = getModule("alias_ok");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getAliases(), nullptr);
  ASSERT_EQ(m->getAliases()->size(), 1u);
  const hldb::Alias *const alias = m->getAliases()->front();
  const hldb::Operation *const lhs = alias->getLhs<hldb::Operation>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getOpType(), vpiConcatOp);
  ASSERT_NE(lhs->getOperands(), nullptr);
  ASSERT_EQ(lhs->getOperands()->size(), 4u);
  const char *const texts[4] = {"A[7:0]", "A[15:8]", "A[23:16]", "A[31:24]"};
  for (uint32_t i = 0; i < 4u; ++i) {
    ASSERT_EQ(lhs->getOperands()->at(i)->getAnyType(), hldb::AnyType::PartSelect) << texts[i];
    const hldb::PartSelect *const ps = static_cast<const hldb::PartSelect *>(lhs->getOperands()->at(i));
    EXPECT_EQ(ps->getName(), std::string_view("A"));
    EXPECT_EQ(ps->getDecompile(), std::string_view(texts[i]));
  }
  ASSERT_NE(alias->getRhs(), nullptr);
  ASSERT_EQ(alias->getRhs()->size(), 1u);
  ASSERT_EQ(alias->getRhs()->front()->getAnyType(), hldb::AnyType::RefObj);
  const hldb::RefObj *const rhs = static_cast<const hldb::RefObj *>(alias->getRhs()->front());
  EXPECT_EQ(rhs->getName(), std::string_view("B"));
  ASSERT_NE(rhs->getActual(), nullptr);
  EXPECT_EQ(rhs->getActual()->getAnyType(), hldb::AnyType::Net);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
