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

// Legal uses of processes, IEEE 1800-2023:
// - Sec 9.3.2: in a fork-join_any or fork-join_none block, a formal argument passed by reference may be
//   referred to "in the initialization value expressions of variables declared in a
//   block_item_declaration of the fork": automatic int y = x; in fork_ref.
// - Sec 9.4.2.4: "A sequence instance can be used directly in an event expression"; its arguments shall
//   be static: @(s(w)) with the module variable w in sequence_event.
// - legal_controls holds the legal counterparts of the rules checked in illegal_process_rules, so that
//   CompilesWithoutErrors fails if one of them is reported: two always_comb procedures writing different
//   bits of e (Sec 9.2.2.2), always_ff with one event control using iff and or (Sec 9.2.2.4), a final
//   procedure without timing controls (Sec 9.2.3) and process::self() (Sec 9.7).
// Arguments: legal_process_forms.hlc

#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/event_control.h>
#include <hldb/fork_stmt.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/task.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class LegalProcessFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "legal_process_forms.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LegalProcessFormsTest, CompilesWithoutErrors) {
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0u);
}

// Line 22: 'automatic int y = x;' declared by the fork, with x a 'ref' formal of task t.
TEST_F(LegalProcessFormsTest, ForkVariableInitializerReadsRefArgument) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("fork_ref", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const t = hldb::findByName<hldb::Task>("t", top->getTaskFuncs());
  ASSERT_NE(t, nullptr);
  ASSERT_NE(t->getIODecls(), nullptr);
  const hldb::IODecl *const x = hldb::findByName<hldb::IODecl>("x", t->getIODecls());
  ASSERT_NE(x, nullptr);
  EXPECT_EQ(x->getDirection(), vpiRef);

  const hldb::ForkStmt *const fork = any_cast<hldb::ForkStmt>(t->getStmt());
  ASSERT_NE(fork, nullptr) << "the task body is 'fork ... join_none'";
  EXPECT_EQ(fork->getJoinType(), vpiJoinNone);
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("y", fork->getVariables());
  ASSERT_NE(y, nullptr) << "y is declared by the fork";
  EXPECT_TRUE(y->getAutomatic());
  const hldb::RefObj *const init = y->getExpr<hldb::RefObj>();
  ASSERT_NE(init, nullptr) << "y is initialized with x";
  EXPECT_EQ(init->getName(), std::string_view("x"));
  // The formal x is modeled as an io declaration of t and as a variable of t; either is the formal.
  const hldb::Any *const actual = init->getActual();
  ASSERT_NE(actual, nullptr) << "x must bind to the formal of t";
  EXPECT_TRUE((actual == x) || (actual == hldb::findByName<hldb::Variable>("x", t->getVariables())))
      << "x binds to the ref formal x of t";
}

// Line 35: '@(s(w))' -- the event expression is an instance of sequence s with argument w.
TEST_F(LegalProcessFormsTest, SequenceInstanceInEventControlBindsToSequence) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("sequence_event", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::SequenceDecl *const s = hldb::findByName<hldb::SequenceDecl>("s", top->getSequenceDecls());
  ASSERT_NE(s, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::EventControl *const control = any_cast<hldb::EventControl>(init->getStmt());
  ASSERT_NE(control, nullptr);
  ASSERT_NE(control->getCondition(), nullptr);
  ASSERT_EQ(control->getCondition()->getAnyType(), hldb::AnyType::SequenceInst);
  const hldb::SequenceInst *const inst = static_cast<const hldb::SequenceInst *>(control->getCondition());
  EXPECT_EQ(inst->getSequenceDecl(), s);
  ASSERT_NE(inst->getArguments(), nullptr);
  ASSERT_EQ(inst->getArguments()->size(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
