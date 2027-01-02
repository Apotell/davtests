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
// - labels_and_scopes: "A label can be specified before any procedural statement" (Sec 9.3.5); "An unnamed
//   block creates a new hierarchy scope only if it directly contains a block item declaration" and the
//   variables of a block in a module are static (Sec 9.3.4); a wait on the triggered method of a named
//   sequence (Sec 9.4.4); a matching name after the end keyword of a module, function, task, covergroup,
//   clocking block, property, sequence, class, interface, package, program, checker and primitive
//   (Sec 9.3.4).
// - many_procs: "There shall be no limit to the number of initial and always procedures that can be defined
//   in a module" (Sec 9.2).
// - comb_latch: "Software tools should perform additional checks to warn if the behavior within an
//   always_comb procedure does not represent combinational logic, such as if latched behavior can be
//   inferred" (Sec 9.2.2.2). q is not assigned when en is 0, so HLC warns; r is assigned on every path.
// Arguments: legal_process_forms.hlc

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/cover_group.h>
#include <hldb/event_control.h>
#include <hldb/fork_stmt.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/task.h>
#include <hldb/udp_defn.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/wait_stmt.h>

#include <gtest/gtest.h>

namespace hlc {

namespace {
// The block that is the statement of an initial procedure of module and declares variable.
const hldb::Begin *findInitialBlockDeclaring(const hldb::Module *module, std::string_view variable) {
  if (module->getProcesses() == nullptr) return nullptr;
  for (const hldb::Any *process : *module->getProcesses()) {
    const hldb::Initial *const init = any_cast<hldb::Initial>(process);
    if (init == nullptr) continue;
    const hldb::Begin *const block = any_cast<hldb::Begin>(init->getStmt());
    if ((block != nullptr) && (hldb::findByName<hldb::Variable>(variable, block->getVariables()) != nullptr)) {
      return block;
    }
  }
  return nullptr;
}
}  // namespace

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

// Line 56: 'lbl_a: a = 1;' -- the label names the assignment (Sec 9.3.5).
TEST_F(LegalProcessFormsTest, LabelNamesProceduralStatement) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("labels_and_scopes", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::Assignment *labeled = nullptr;
  for (const hldb::Any *process : *top->getProcesses()) {
    const hldb::Initial *const init = any_cast<hldb::Initial>(process);
    if (init == nullptr) continue;
    const hldb::Begin *const block = any_cast<hldb::Begin>(init->getStmt());
    if ((block != nullptr) && (labeled == nullptr)) {
      labeled = hldb::findByName<hldb::Assignment>("lbl_a", block->getStmts());
    }
  }
  ASSERT_NE(labeled, nullptr) << "the assignment is named lbl_a";
  EXPECT_TRUE(labeled->getBlocking());
}

// Lines 58-61: 'begin int x; x = 1; end' -- the unnamed block declares x, so it is the scope of x
// (Sec 9.3.4).
TEST_F(LegalProcessFormsTest, UnnamedBlockWithDeclarationIsScope) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("labels_and_scopes", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const block = findInitialBlockDeclaring(top, "x");
  ASSERT_NE(block, nullptr) << "x is declared by the block";
  EXPECT_TRUE(block->getName().empty());
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", block->getVariables());
  EXPECT_EQ(x->getParent(), block);
  EXPECT_EQ(hldb::findByName<hldb::Variable>("x", top->getVariables()), nullptr) << "x is not a module variable";
}

// Lines 62-65: 'begin : nb int y; ... end' -- a variable of a block in a module is static (Sec 9.3.4).
TEST_F(LegalProcessFormsTest, VariableOfNamedBlockIsStatic) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("labels_and_scopes", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const block = findInitialBlockDeclaring(top, "y");
  ASSERT_NE(block, nullptr) << "y is declared by the block";
  EXPECT_EQ(block->getName(), std::string_view("nb"));
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("y", block->getVariables());
  EXPECT_FALSE(y->getAutomatic());
}

// Line 66: 'wait (s2.triggered)' -- the triggered method of the named sequence s2 (Sec 9.4.4).
TEST_F(LegalProcessFormsTest, WaitOnTriggeredMethodOfSequence) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("labels_and_scopes", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::SequenceDecl *const s2 = hldb::findByName<hldb::SequenceDecl>("s2", top->getSequenceDecls());
  ASSERT_NE(s2, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::WaitStmt *wait = nullptr;
  for (const hldb::Any *process : *top->getProcesses()) {
    const hldb::Initial *const init = any_cast<hldb::Initial>(process);
    if ((init != nullptr) && (wait == nullptr)) wait = any_cast<hldb::WaitStmt>(init->getStmt());
  }
  ASSERT_NE(wait, nullptr);
  const hldb::FuncCall *const call = wait->getCondition<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "the condition is a call of the triggered method";
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  ASSERT_NE(call->getPrefix(), nullptr);
  ASSERT_EQ(call->getPrefix()->getAnyType(), hldb::AnyType::SequenceInst);
  EXPECT_EQ(static_cast<const hldb::SequenceInst *>(call->getPrefix())->getSequenceDecl(), s2);
}

// Lines 67-103: the name after the end keyword matches the name of the construct (Sec 9.3.4). HLC
// records the end name of a module, function, task, covergroup, class, interface, package and primitive.
TEST_F(LegalProcessFormsTest, EndNamesMatchConstructNames) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("labels_and_scopes", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getEndLabel(), std::string_view("labels_and_scopes"));
  const hldb::Function *const f = hldb::findByName<hldb::Function>("f", top->getTaskFuncs());
  ASSERT_NE(f, nullptr);
  EXPECT_EQ(f->getEndLabel(), std::string_view("f"));
  const hldb::Task *const t = hldb::findByName<hldb::Task>("t", top->getTaskFuncs());
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getEndLabel(), std::string_view("t"));
  const hldb::CoverGroup *const cg = hldb::findByName<hldb::CoverGroup>("cg", top->getCoverGroups());
  ASSERT_NE(cg, nullptr);
  EXPECT_EQ(cg->getEndLabel(), std::string_view("cg"));
  const hldb::ClassDefn *c = nullptr;
  ASSERT_NE(m_design->getUnits(), nullptr);
  for (const hldb::Unit *unit : *m_design->getUnits()) {
    if (c == nullptr) c = hldb::findByDefName<hldb::ClassDefn>("named_class", unit->getClassDefns());
  }
  ASSERT_NE(c, nullptr) << "the class is declared in the compilation unit";
  EXPECT_EQ(c->getEndLabel(), std::string_view("named_class"));
  const hldb::Interface *const i = hldb::findByDefName<hldb::Interface>("named_if", m_design->getAllInterfaces());
  ASSERT_NE(i, nullptr);
  EXPECT_EQ(i->getEndLabel(), std::string_view("named_if"));
  const hldb::Package *const p = hldb::findByDefName<hldb::Package>("named_pkg", m_design->getAllPackages());
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getEndLabel(), std::string_view("named_pkg"));
  const hldb::UdpDefn *const u = hldb::findByName<hldb::UdpDefn>("named_udp", m_design->getAllUdps());
  ASSERT_NE(u, nullptr);
  EXPECT_EQ(u->getEndLabel(), std::string_view("named_udp"));
}

// Lines 105-116: three initial procedures, five always procedures (always, always_comb, always_latch) and
// one final procedure in one module (Sec 9.2).
TEST_F(LegalProcessFormsTest, AnyNumberOfProcedures) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("many_procs", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  uint32_t initials = 0;
  uint32_t always = 0;
  uint32_t finals = 0;
  for (const hldb::Any *process : *top->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
    if (process->getAnyType() == hldb::AnyType::Always) ++always;
    if (process->getAnyType() == hldb::AnyType::FinalStmt) ++finals;
  }
  EXPECT_EQ(initials, 3u);
  EXPECT_EQ(always, 5u);
  EXPECT_EQ(finals, 1u);
}

// Line 120: 'always_comb if (en) q = d;' -- q keeps its value when en is 0, a latch (Sec 9.2.2.2).
TEST_F(LegalProcessFormsTest, WarnsOnLatchInAlwaysComb) {
  EXPECT_NE(findEvent(EventType::UnexpectedProcedureBehavior, "q", 120, 23), nullptr) << "always_comb if (en) q = d;";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
