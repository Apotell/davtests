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

// Spec-based validation of basic string literal usage per IEEE 1800-2017 Sec 5.9.
//
// Key Sec 5.9 rules under test:
//   1. "A string is a sequence of characters enclosed by double quotes."
//   2. "The number of bits required to hold a string is 8 times the number of
//      characters in the string."
//   3. String literals used in expressions are treated as unsigned integer
//      constants of type vpiStringConst (6).
//
// Sec 5.3 rules under test (the fixture is also tagged 5.3):
//   4. "White space shall contain the characters for spaces, tabs, newlines,
//      form feeds, and end of file. These characters shall be ignored except
//      when they serve to separate other lexical tokens" -- a tab separates
//      tokens.
//   5. "However, blanks and tabs shall be considered significant characters
//      in string literals" -- a tab in a string is one of its characters.
//
// SV source (module top):
//   16:   logic<TAB>separated_by_tab;
//   17:   initial begin
//   18:     $display("one line");
//   19:     $display("tab<TAB>here");
//   20:   end
//
// HLDB representation:
//   Variable separated_by_tab.
//   Two $display SysTaskCalls; the first has one Constant argument:
//     constType = vpiStringConst (6)
//     size      = 64   -- "one line" = 8 characters x 8 bits = 64 bits (correct)
//     value     = "one line"
//     typespec  = StringTypespec
//   The second's argument holds the tab: value "tab<TAB>here", size 64.
//
// Note on size correctness:
//   Unlike Sec 5.9.1 escape-sequence strings (which HLC stores verbatim and
//   gets the wrong size), plain strings with no escape sequences are sized
//   correctly. "one line" has 8 characters so size=64 is the spec-correct
//   value. All tests below PASS.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_typespec.h>
#include <hldb/string_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>

namespace hlc {

class StringBasics : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.9-string-basics.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Begin *getBegin(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getProcesses() || m->getProcesses()->empty()) return nullptr;
  const auto *initial = any_cast<const hldb::Initial *>((*m->getProcesses())[0]);
  if (!initial) return nullptr;
  return initial->getStmt<hldb::Begin>();
}

static const hldb::SysTaskCall *getDisplayCall(const hldb::Design *d) {
  const hldb::Begin *begin = getBegin(d);
  if (!begin || !begin->getStmts() || begin->getStmts()->empty()) return nullptr;
  return any_cast<const hldb::SysTaskCall *>((*begin->getStmts())[0]);
}

static const hldb::Constant *getStringArg(const hldb::Design *d) {
  const hldb::SysTaskCall *call = getDisplayCall(d);
  if (!call || !call->getArguments() || call->getArguments()->empty()) return nullptr;
  const hldb::NamedArgument *const arg0 = call->getArguments()->at(0);
  return arg0->getHighConn<hldb::Constant>();
}

// ----
// Module structure
// ----
TEST_F(StringBasics, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

TEST_F(StringBasics, ModuleHasNoNets) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  // The module declares one variable (separated_by_tab) and no net.
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty()) << "module top has no net declarations";
}

// ----
// Initial block structure
// ----
TEST_F(StringBasics, InitialBlockHasBegin) { ASSERT_NE(getBegin(m_design), nullptr) << "initial begin not found"; }

TEST_F(StringBasics, BeginHasTwoStatements) {
  const hldb::Begin *const begin = getBegin(m_design);
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 2u) << "expected 2 statements: $display(\"one line\") and $display(\"tab\\there\")";
}

// ----
// $display call
// ----
TEST_F(StringBasics, StatementIsDisplayCall) {
  const hldb::SysTaskCall *const call = getDisplayCall(m_design);
  ASSERT_NE(call, nullptr) << "stmt[0] is not a SysTaskCall";
  EXPECT_EQ(call->getName(), "$display") << "system call must be $display";
}

TEST_F(StringBasics, DisplayCallHasOneArgument) {
  const hldb::SysTaskCall *const call = getDisplayCall(m_design);
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr) << "$display has no argument list";
  EXPECT_EQ(call->getArguments()->size(), 1u) << "$display(\"one line\") has exactly 1 argument";
}

// ----
// Sec 5.9: the string literal "one line" as a $display argument.
// vpiStringConst (6) is the correct const type for all string literals.
// ----
TEST_F(StringBasics, Argument_IsStringConstType) {
  const hldb::Constant *const c = getStringArg(m_design);
  ASSERT_NE(c, nullptr) << "argument is not a Constant";
  EXPECT_EQ(c->getConstType(), 6) << "Sec 5.9: string literal must be vpiStringConst (6)";
}

// ----
// Sec 5.9: size = 8 x number of characters.
// "one line" = 8 characters -> 8 x 8 = 64 bits.
// No escape sequences -- HLC correctly computes the size (64).
// ----
TEST_F(StringBasics, Argument_SizeIs64PerSpec) {
  const hldb::Constant *const c = getStringArg(m_design);
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 64) << "Sec 5.9: \"one line\" = 8 characters x 8 bits = 64 bits";
}

// ----
// Sec 5.9: the string value stored in HLDB must match the source characters.
// vpiValue returns the raw string content without surrounding double quotes.
// ----
TEST_F(StringBasics, Argument_ValueIsOneLine) {
  const hldb::Constant *const c = getStringArg(m_design);
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getValue(), "one line") << "Sec 5.9: string literal value must be \"one line\"";
}

// ----
// Sec 5.9: string literals carry a StringTypespec -- not LogicTypespec or any
// other integral typespec.
// ----
TEST_F(StringBasics, Argument_HasStringTypespec) {
  const hldb::Constant *const c = getStringArg(m_design);
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getTypespec(), nullptr) << "string constant has no typespec";
  EXPECT_NE(c->getTypespec()->getActual<hldb::StringTypespec>(), nullptr)
      << "Sec 5.9: string literal must have a StringTypespec in HLDB";
}

// ----
// Sec 5.3: a tab is white space and separates tokens: "logic<TAB>separated_by_tab"
// declares a variable.
// ----
TEST_F(StringBasics, TabSeparatesTokens) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("separated_by_tab", m->getVariables());
  ASSERT_NE(v, nullptr) << "variable 'separated_by_tab' not found";
  EXPECT_EQ(v->getStartLine(), 16u);
}

// ----
// Sec 5.3: a tab in a string literal is a significant character. "tab<TAB>here"
// holds 8 characters, the tab among them: 64 bits (Sec 5.9).
// ----
TEST_F(StringBasics, TabIsSignificantInStringLiteral) {
  const hldb::Begin *const begin = getBegin(m_design);
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 2u);
  const hldb::SysTaskCall *const call = any_cast<const hldb::SysTaskCall *>((*begin->getStmts())[1]);
  ASSERT_NE(call, nullptr) << "stmt[1] is not a SysTaskCall";
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::Constant *const c = call->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(c, nullptr) << "argument is not a Constant";
  EXPECT_EQ(c->getValue(), std::string_view("tab\there"));
  EXPECT_EQ(c->getSize(), 64) << "Sec 5.9: 8 characters, the tab included, x 8 bits";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
