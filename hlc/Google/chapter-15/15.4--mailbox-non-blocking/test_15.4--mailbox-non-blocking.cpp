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

// ============================================================================
// SystemVerilog source under test:
// tests/Google/chapter-15/15.4--mailbox-non-blocking.sv
// ----------------------------------------------------------------------------
// // Copyright (C) 2019-2021  The SymbiFlow Authors.
// //
// // Use of this source code is governed by a ISC-style
// // license that can be found in the LICENSE file or at
// // https://opensource.org/licenses/ISC
// //
// // SPDX-License-Identifier: ISC
//
// /*
// :name: mailbox_non_blocking
// :description: non-blocking mailbox test
// :tags: 15.4
// */
// module top();
//
// mailbox m;
//
// initial begin
//   m = new();
//   string msg = "abc";
//   string r;
//   string r_peek;
//   m.try_put(msg);
//   m.peek(r_peek);
//   $display(":assert: (%d == 1)", m.num());
//   m.try_get(r);
//   $display(":assert: ('%s' == '%s')", r, r_peek);
// end
//
// endmodule
// ============================================================================
//
// IEEE 1800-2023 constructs under test (Sec 15.4, "Mailboxes"):
//   - `mailbox m;`          declaration of an (unparameterized/generic) mailbox handle
//   - `m = new();`          mailbox construction
//   - `m.try_put(msg);`     non-blocking put -- returns immediately with an int
//                           status (0 = failed, nonzero = succeeded); called
//                           here as a bare statement, discarding that status
//   - `m.peek(r_peek);`     blocking, non-destructive read of the front message
//   - `m.num()`             returns the number of messages currently queued
//   - `m.try_get(r);`       non-blocking get -- returns immediately with an int
//                           status, discarded here the same way
//
// This file is the non-blocking counterpart of
// test_15.4--mailbox-blocking.cpp: put()/get() (tasks, may block) are
// replaced with try_put()/try_get() (functions, never block, report success
// via an int return value). peek() is unchanged -- Sec 15.4 defines only one
// (blocking) form of peek().
//
// Each method call (`m.try_put(msg)` etc.) is a MethodTaskCall/MethodFuncCall
// named after the bare method, whose vpiPrefix (getPrefix()) is the receiver
// RefObj `m` bound to the Variable `m` (IEEE 1800-2023 Sec 37.42 detail 2).
//
// NOT CHECKED (out of scope regardless of the above):
//   - The exact object type produced by `new()` for a builtin class: no
//     header anywhere in build/include/hldb/ models a class-construction
//     expression, so the assignment's right-hand side is only checked for
//     presence, not for a specific type.
//   - Runtime values: whether try_put()/try_get() actually return nonzero,
//     whether num() actually reports 1, or whether get() actually returns
//     the same message peek() saw, cannot be observed -- HLC is a
//     compiler/elaborator with no simulation.
// ============================================================================

#include <hldb/Utils.h>
#include <hldb/any_type.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/method_task_call.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {
class MailboxNonBlockingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "15.4--mailbox-non-blocking.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};
// ... All tests belonging to MailboxNonBlockingTest go here!

TEST_F(MailboxNonBlockingTest, ModuleTopShouldExistButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr) << "module 'top' should exist -- 'mailbox m;' is legal per IEEE 1800-2023 "
                              "Sec 15.4, but HLC's parser currently rejects it with a syntax error "
                              "(see file header), so no module in this design ends up named 'top'.";
}

TEST_F(MailboxNonBlockingTest, MailboxVariableShouldHaveMailboxClassTypeButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);

  const hldb::Variable *const m = hldb::findByName<hldb::Variable>("m", top->getVariables());
  ASSERT_NE(m, nullptr) << "'mailbox m;' should declare a Variable named 'm' inside module top";

  ASSERT_NE(m->getTypespec(), nullptr) << "'m' should have a typespec reference";
  const hldb::Typespec *const actual = m->getTypespec()->getActual();
  ASSERT_NE(actual, nullptr) << "'m's typespec reference should resolve to something";
  const hldb::ClassTypespec *const classType = any_cast<hldb::ClassTypespec>(actual);
  ASSERT_NE(classType, nullptr) << "'m' should be typed with a ClassTypespec (its declared type is the "
                                    "builtin class 'mailbox')";
  EXPECT_EQ(classType->getName(), "mailbox");
  EXPECT_NE(classType->getClassDefn(), nullptr) << "'mailbox' should resolve to a builtin ClassDefn";
}

TEST_F(MailboxNonBlockingTest, ConstructionAssignmentShouldExistButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u) << "module top should have exactly one process (the initial block)";

  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  ASSERT_NE(init->getStmt(), nullptr) << "'initial begin ... end' should always produce a Begin";
  const hldb::Begin *const body = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(body, nullptr) << "explicit begin/end should produce a Begin scope node";

  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 6u)
      << "the begin/end block should contain exactly six statements: 'm = new();', 'm.try_put(msg);', "
         "'m.peek(r_peek);', the first $display, 'm.try_get(r);', the second $display -- the three local "
         "'string' declarations (msg, r, r_peek) are variable declarations, not statements";

  ASSERT_FALSE(body->getStmts()->empty());
  const hldb::Any *const firstStmt = body->getStmts()->at(0);
  ASSERT_NE(firstStmt, nullptr) << "'m = new();' should produce some statement";
  const hldb::Assignment *const construct = any_cast<hldb::Assignment>(firstStmt);
  ASSERT_NE(construct, nullptr) << "'m = new();' should be an Assignment";

  ASSERT_NE(construct->getLhs(), nullptr);
  const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(construct->getLhs());
  ASSERT_NE(lhs, nullptr) << "the assignment target should be a RefObj";
  EXPECT_EQ(lhs->getName(), "m");

  EXPECT_NE(construct->getRhs(), nullptr) << "'new()' should produce some right-hand-side expression "
                                              "(see file header: no dedicated 'new' object type exists "
                                              "in this object model to check further than presence)";
}

TEST_F(MailboxNonBlockingTest, LocalStringVariablesShouldExistButDoNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(body, nullptr);

  EXPECT_NE(hldb::findByName<hldb::Variable>("msg", body->getVariables()), nullptr)
      << "'string msg = \"abc\";' should declare a local Variable 'msg' in the begin/end block's scope";
  EXPECT_NE(hldb::findByName<hldb::Variable>("r", body->getVariables()), nullptr)
      << "'string r;' should declare a local Variable 'r'";
  EXPECT_NE(hldb::findByName<hldb::Variable>("r_peek", body->getVariables()), nullptr)
      << "'string r_peek;' should declare a local Variable 'r_peek'";
}

// Sec 6.21: "Variable declarations shall precede any statements within a procedural block." The three
// string declarations (lines 21-23) follow the statement "m = new();" (line 20).
TEST_F(MailboxNonBlockingTest, DeclarationsAfterStatementAreReported) {
  EXPECT_NE(findEvent(EventType::CompMisplacedDeclaration, "begin", 21, 9), nullptr) << "string msg";
  EXPECT_NE(findEvent(EventType::CompMisplacedDeclaration, "begin", 22, 9), nullptr) << "string r";
  EXPECT_NE(findEvent(EventType::CompMisplacedDeclaration, "begin", 23, 9), nullptr) << "string r_peek";
}

TEST_F(MailboxNonBlockingTest, TryPutShouldBeNonBlockingMethodFuncCallWithOneArgumentButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(body, nullptr);
  ASSERT_EQ(body->getStmts()->size(), 6u);

  const hldb::Any *const secondStmt = body->getStmts()->at(1);
  ASSERT_NE(secondStmt, nullptr) << "'m.try_put(msg);' should produce some statement";
  // try_put() returns an int status (Sec 15.4), so it should be a
  // MethodFuncCall used as a bare statement (its return value discarded),
  // not a MethodTaskCall like the blocking put().
  const hldb::MethodFuncCall *const tryPut = any_cast<hldb::MethodFuncCall>(secondStmt);
  ASSERT_NE(tryPut, nullptr) << "try_put() returns an int status, so this should be a MethodFuncCall";
  EXPECT_EQ(tryPut->getName(), std::string_view("try_put"));
  // 37.42 detail 2: vpiPrefix is the object the method is applied to, 'm'.
  const hldb::RefObj *const ro = tryPut->getPrefix<hldb::RefObj>();
  ASSERT_NE(ro, nullptr) << "the receiver of m.try_put(msg) should be a RefObj 'm'";
  EXPECT_EQ(ro->getName(), std::string_view("m"));
  EXPECT_NE(ro->getActual(), nullptr);
  EXPECT_EQ(ro->getActual(), hldb::findByName<hldb::Variable>("m", top->getVariables()));
  ASSERT_NE(tryPut->getArguments(), nullptr);
  ASSERT_EQ(tryPut->getArguments()->size(), 1u) << "try_put() takes exactly one argument, the message";
  const hldb::NamedArgument *const arg0 = tryPut->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::RefObj *const arg = arg0->getHighConn<hldb::RefObj>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getName(), "msg");
}

TEST_F(MailboxNonBlockingTest, PeekShouldBeBlockingMethodTaskCallWithOneArgumentButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(body, nullptr);
  ASSERT_EQ(body->getStmts()->size(), 6u);

  const hldb::Any *const thirdStmt = body->getStmts()->at(2);
  ASSERT_NE(thirdStmt, nullptr) << "'m.peek(r_peek);' should produce some statement";
  const hldb::MethodTaskCall *const peek = any_cast<hldb::MethodTaskCall>(thirdStmt);
  // Sec 15.4 defines only one (blocking) form of peek() -- there is no
  // "try_peek". peek() does not remove the message from the mailbox; that
  // non-destructive behavior is a runtime effect and cannot be checked here.
  ASSERT_NE(peek, nullptr) << "peek() is a task (Sec 15.4: it may block), so this should be a MethodTaskCall";
  EXPECT_EQ(peek->getName(), std::string_view("peek"));
  // 37.42 detail 2: vpiPrefix is the object the method is applied to, 'm'.
  const hldb::RefObj *const ro = peek->getPrefix<hldb::RefObj>();
  ASSERT_NE(ro, nullptr) << "the receiver of m.peek(r_peek) should be a RefObj 'm'";
  EXPECT_EQ(ro->getName(), std::string_view("m"));
  EXPECT_NE(ro->getActual(), nullptr);
  EXPECT_EQ(ro->getActual(), hldb::findByName<hldb::Variable>("m", top->getVariables()));
  ASSERT_NE(peek->getArguments(), nullptr);
  ASSERT_EQ(peek->getArguments()->size(), 1u) << "peek() takes exactly one argument, the output variable";
  const hldb::NamedArgument *const arg0 = peek->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::RefObj *const arg = arg0->getHighConn<hldb::RefObj>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getName(), "r_peek");
}

TEST_F(MailboxNonBlockingTest, TryGetShouldBeNonBlockingMethodFuncCallWithOneArgumentButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(body, nullptr);
  ASSERT_EQ(body->getStmts()->size(), 6u);

  const hldb::Any *const fifthStmt = body->getStmts()->at(4);
  ASSERT_NE(fifthStmt, nullptr) << "'m.try_get(r);' should produce some statement";
  const hldb::MethodFuncCall *const tryGet = any_cast<hldb::MethodFuncCall>(fifthStmt);
  ASSERT_NE(tryGet, nullptr) << "try_get() returns an int status, so this should be a MethodFuncCall";
  EXPECT_EQ(tryGet->getName(), std::string_view("try_get"));
  // 37.42 detail 2: vpiPrefix is the object the method is applied to, 'm'.
  const hldb::RefObj *const ro = tryGet->getPrefix<hldb::RefObj>();
  ASSERT_NE(ro, nullptr) << "the receiver of m.try_get(r) should be a RefObj 'm'";
  EXPECT_EQ(ro->getName(), std::string_view("m"));
  EXPECT_NE(ro->getActual(), nullptr);
  EXPECT_EQ(ro->getActual(), hldb::findByName<hldb::Variable>("m", top->getVariables()));
  ASSERT_NE(tryGet->getArguments(), nullptr);
  ASSERT_EQ(tryGet->getArguments()->size(), 1u) << "try_get() takes exactly one argument, the output variable";
  const hldb::NamedArgument *const arg0 = tryGet->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::RefObj *const arg = arg0->getHighConn<hldb::RefObj>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getName(), "r");
}

TEST_F(MailboxNonBlockingTest, NumShouldBeMethodFuncCallUsedAsDisplayArgumentButDoesNot) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(body, nullptr);
  ASSERT_EQ(body->getStmts()->size(), 6u);

  const hldb::Any *const fourthStmt = body->getStmts()->at(3);
  ASSERT_NE(fourthStmt, nullptr) << "'$display(\":assert: (%d == 1)\", m.num());' should produce some statement";
  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(fourthStmt);
  ASSERT_NE(display, nullptr) << "'$display(...)' should be a SysTaskCall";
  EXPECT_EQ(display->getName(), "$display");
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u) << "$display() here takes the format string plus m.num()";

  const hldb::NamedArgument *const arg1 = display->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::Any *const secondArg = arg1->getHighConn();
  ASSERT_NE(secondArg, nullptr) << "'m.num()' should produce some expression";
  const hldb::MethodFuncCall *const num = any_cast<hldb::MethodFuncCall>(secondArg);
  ASSERT_NE(num, nullptr) << "num() returns a value (Sec 15.4: the number of queued messages), so this "
                              "should be a MethodFuncCall, not a MethodTaskCall";
  EXPECT_EQ(num->getName(), std::string_view("num"));
  // 37.42 detail 2: vpiPrefix is the object the method is applied to, 'm'.
  const hldb::RefObj *const ro = num->getPrefix<hldb::RefObj>();
  ASSERT_NE(ro, nullptr) << "the receiver of m.num() should be a RefObj 'm'";
  EXPECT_EQ(ro->getName(), std::string_view("m"));
  EXPECT_NE(ro->getActual(), nullptr);
  EXPECT_EQ(ro->getActual(), hldb::findByName<hldb::Variable>("m", top->getVariables()));
  EXPECT_TRUE(num->getArguments() == nullptr || num->getArguments()->empty()) << "num() takes no arguments";
}

// IEEE 1800-2023 Sec 6.21: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword, to show whether the
// initialization runs once or on every entry.
TEST_F(MailboxNonBlockingTest, StaticInitializerNeedsExplicitLifetime) {
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, "msg", 21, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
