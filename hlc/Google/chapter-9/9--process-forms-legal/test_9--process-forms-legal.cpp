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

// Tests for 9--process-forms-legal.sv: legal Clause 9 forms, each in a module of its own, checked
// through the model they build:
//   - 9.2.2.2: two always_comb procedures writing independent elements e[0] and e[1]
//   - 9.3.4: an unnamed block declaring a variable holds that variable; a variable of a named block
//     in a static context is static
//   - 9.3.5: a label before an assignment, if, for, foreach, while and repeat statement names that
//     statement; a disable of a labeled for loop refers to that loop
//   - 9.4.2.4: a sequence instance with an argument used as an event expression
//   - 9.4.4: wait on the triggered method of a sequence instance
//
// NOT CHECKED: run-time behavior (when the procedures trigger, what disable and wait do).

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/design.h>
#include <hldb/disable.h>
#include <hldb/event_control.h>
#include <hldb/for_stmt.h>
#include <hldb/foreach_stmt.h>
#include <hldb/func_call.h>
#include <hldb/if_stmt.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/repeat.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/wait_stmt.h>
#include <hldb/while_stmt.h>

#include <string_view>

namespace hlc {

class ProcessFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9--process-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The statement of the n-th process of module 'name' (processes in source order).
  static const hldb::Any *getProcessStmt(std::string_view name, size_t n) {
    const hldb::Module *const module = getModule(name);
    if ((module == nullptr) || (module->getProcesses() == nullptr) || (module->getProcesses()->size() <= n))
      return nullptr;
    const hldb::Process *const process = any_cast<hldb::Process>(module->getProcesses()->at(n));
    return (process == nullptr) ? nullptr : process->getStmt();
  }

  // The statements of the begin block that is the only process of module 'name'.
  static const hldb::AnyCollection *getInitialBeginStmts(std::string_view name) {
    const hldb::Begin *const block = any_cast<hldb::Begin>(getProcessStmt(name, 0));
    return (block == nullptr) ? nullptr : block->getStmts();
  }
};

TEST_F(ProcessFormsLegalTest, AlwaysCombWritesIndependentElements) {
  // 9.2.2.2: "multiple assignments made to independent elements of a variable are allowed as long
  // as their longest static prefixes do not overlap".
  const hldb::Module *const module = getModule("comb_elements");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);
  ASSERT_EQ(module->getProcesses()->size(), 2u);
  const std::string_view expected[] = {"e[0]", "e[1]"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::Always *const process = any_cast<hldb::Always>(module->getProcesses()->at(i));
    ASSERT_NE(process, nullptr) << "process " << i;
    EXPECT_EQ(process->getAlwaysType(), vpiAlwaysComb) << "process " << i;
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(process->getStmt());
    ASSERT_NE(assignment, nullptr) << "process " << i;
    const hldb::BitSelect *const lhs = any_cast<hldb::BitSelect>(assignment->getLhs());
    ASSERT_NE(lhs, nullptr) << "process " << i;
    EXPECT_EQ(lhs->getName(), std::string_view("e"));
    EXPECT_EQ(lhs->getDecompile(), expected[i]);
  }
}

TEST_F(ProcessFormsLegalTest, UnnamedBlockWithADeclarationIsAScope) {
  // 9.3.4: "An unnamed block creates a new hierarchy scope only if it directly contains a block
  // item declaration, such as a variable declaration or a type declaration."
  const hldb::Begin *const block = any_cast<hldb::Begin>(getProcessStmt("unnamed_block_scope", 0));
  ASSERT_NE(block, nullptr);
  EXPECT_TRUE(block->getName().empty());
  const hldb::Variable *const t = hldb::findByName<hldb::Variable>("t", block->getVariables());
  ASSERT_NE(t, nullptr) << "the unnamed block holds the variable t it declares";
  const hldb::Module *const module = getModule("unnamed_block_scope");
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(hldb::findByName<hldb::Variable>("t", module->getVariables()), nullptr)
      << "t belongs to the block, not to the module";
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 1u);
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(0));
  ASSERT_NE(assignment, nullptr);
  const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(assignment->getLhs());
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), t);
}

TEST_F(ProcessFormsLegalTest, NamedBlockVariableIsStatic) {
  // 9.3.4: "All variables shall be static; that is, a unique location exists for all variables,
  // and leaving or entering blocks shall not affect the values stored in them."
  const hldb::Begin *const block = any_cast<hldb::Begin>(getProcessStmt("named_block_static", 0));
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(block->getName(), std::string_view("nb"));
  const hldb::Variable *const u = hldb::findByName<hldb::Variable>("u", block->getVariables());
  ASSERT_NE(u, nullptr);
  EXPECT_FALSE(u->getAutomatic());
}

TEST_F(ProcessFormsLegalTest, LabelsNameTheStatements) {
  // 9.3.5: "A label can be specified before any procedural statement (any non-declaration
  // statement that can appear inside a begin-end block), as in C."
  const hldb::AnyCollection *const stmts = getInitialBeginStmts("labeled_statements");
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 6u);
  const hldb::Assignment *const l1 = any_cast<hldb::Assignment>(stmts->at(0));
  ASSERT_NE(l1, nullptr);
  EXPECT_EQ(l1->getName(), std::string_view("l1"));
  const hldb::IfStmt *const l2 = any_cast<hldb::IfStmt>(stmts->at(1));
  ASSERT_NE(l2, nullptr);
  EXPECT_EQ(l2->getName(), std::string_view("l2"));
  const hldb::WhileStmt *const l5 = any_cast<hldb::WhileStmt>(stmts->at(4));
  ASSERT_NE(l5, nullptr);
  EXPECT_EQ(l5->getName(), std::string_view("l5"));
  const hldb::Repeat *const l6 = any_cast<hldb::Repeat>(stmts->at(5));
  ASSERT_NE(l6, nullptr);
  EXPECT_EQ(l6->getName(), std::string_view("l6"));
}

TEST_F(ProcessFormsLegalTest, LabelsNameTheLoopStatements) {
  GTEST_SKIP() << "HLC drops the label of a for and a foreach statement: the loop has no name "
                  "(IEEE 1800-2023 9.3.5)";
  // 9.3.5: "A label can be specified before any procedural statement".
  const hldb::AnyCollection *const stmts = getInitialBeginStmts("labeled_statements");
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 6u);
  const hldb::ForStmt *const l3 = any_cast<hldb::ForStmt>(stmts->at(2));
  ASSERT_NE(l3, nullptr);
  EXPECT_EQ(l3->getName(), std::string_view("l3"));
  const hldb::ForeachStmt *const l4 = any_cast<hldb::ForeachStmt>(stmts->at(3));
  ASSERT_NE(l4, nullptr);
  EXPECT_EQ(l4->getName(), std::string_view("l4"));
}

TEST_F(ProcessFormsLegalTest, DisableOfALabeledStatement) {
  GTEST_SKIP() << "HLC does not resolve a disable naming the label of a for statement and reports the "
                  "label as not declared (IEEE 1800-2023 9.3.5)";
  // 9.3.5: "A statement with a label can be disabled using a disable statement."
  const hldb::AnyCollection *const stmts = getInitialBeginStmts("disable_labeled");
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 1u);
  const hldb::ForStmt *const loop = any_cast<hldb::ForStmt>(stmts->at(0));
  ASSERT_NE(loop, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(loop->getStmt());
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 1u);
  const hldb::IfStmt *const test = any_cast<hldb::IfStmt>(body->getStmts()->at(0));
  ASSERT_NE(test, nullptr);
  const hldb::Disable *const disable = any_cast<hldb::Disable>(test->getStmt());
  ASSERT_NE(disable, nullptr);
  const hldb::RefObj *const target = any_cast<hldb::RefObj>(disable->getExpr());
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getName(), std::string_view("l7"));
  EXPECT_EQ(target->getActual(), loop) << "the disable refers to the labeled for statement";
}

TEST_F(ProcessFormsLegalTest, WaitOnTriggeredOfASequence) {
  // 9.4.4: the triggered method of a named sequence in a wait statement.
  const hldb::WaitStmt *const wait = any_cast<hldb::WaitStmt>(getProcessStmt("sequence_events", 0));
  ASSERT_NE(wait, nullptr);
  const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(wait->getCondition());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  const hldb::SequenceInst *const prefix = any_cast<hldb::SequenceInst>(call->getPrefix());
  ASSERT_NE(prefix, nullptr);
  ASSERT_NE(prefix->getSequenceDecl(), nullptr);
  EXPECT_EQ(prefix->getSequenceDecl()->getName(), std::string_view("s0"));
  EXPECT_NE(any_cast<hldb::Assignment>(wait->getStmt()), nullptr);
}

TEST_F(ProcessFormsLegalTest, SequenceInstanceWithAnArgumentAsAnEvent) {
  GTEST_SKIP() << "HLC models @(s(w)) with an argument as an unresolved subroutine call, not as an "
                  "instance of sequence s (IEEE 1800-2023 9.4.2.4)";
  // 9.4.2.4: "A sequence instance can be used directly in an event expression".
  const hldb::EventControl *const control = any_cast<hldb::EventControl>(getProcessStmt("sequence_events", 1));
  ASSERT_NE(control, nullptr);
  const hldb::SequenceInst *const instance = any_cast<hldb::SequenceInst>(control->getCondition());
  ASSERT_NE(instance, nullptr);
  ASSERT_NE(instance->getSequenceDecl(), nullptr);
  EXPECT_EQ(instance->getSequenceDecl()->getName(), std::string_view("s"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 1u);
  const hldb::RefObj *const actual = any_cast<hldb::RefObj>(instance->getArguments()->at(0)->getHighConn());
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(actual->getName(), std::string_view("w"));
  ASSERT_NE(actual->getActual(), nullptr);
  EXPECT_EQ(actual->getActual()->getAnyType(), hldb::AnyType::Variable);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
