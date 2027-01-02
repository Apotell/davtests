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

// Source under test: tests/Google/chapter-18/18.13.1--urandom_0.sv
//
//   class a;
//       function int unsigned do_urandom();
//           int unsigned x;
//           x = $urandom();
//           return x;
//       endfunction
//   endclass
//
// No module, no UVM import -- just a class with one method. This tool is
// a compiler/elaborator, not a simulator, so this test only checks the
// static declarations, not what "$urandom()" actually returns at
// runtime.
//
// Checked (against IEEE 1800-2023, not against whatever HLC happens to
// output today -- see davtests test writing guide):
//   - Sec 18.13.1 ("$urandom"): "$urandom()" with no argument is the
//     zero-argument form of the system function.
//   - "do_urandom" is a fully-bodied method, so it is modeled as an
//     hldb::Function found via ClassDefn::getMethods() -- not
//     ClassDefn::getTaskFuncDecls() (that collection is for
//     prototype-only declarations) and not Instance::getTaskFuncs()
//     (ClassDefn extends Scope directly, not Instance, so it has no such
//     accessor) -- same modeling already confirmed for the sibling
//     "randomization of scope variables" tests in this chapter.
//   - Sec 6.11 ("int unsigned" is the 2-state 32-bit integer type with
//     the "unsigned" qualifier): the function's return type resolves to
//     an IntTypespec via Function::getReturn(), with getSigned() false.
//   - The function takes no formal arguments: Function::getIODecls() is
//     null/empty.
//   - The local variable "int unsigned x;" belongs to the function's own
//     scope (Function::getVariables()). Per IEEE 1800-2023 37.12, Note 5,
//     a body with more than one statement is wrapped in an unnamed
//     hldb::Begin behind Function::getStmt() that "contains the
//     statements" -- declarations are not statements, so that Begin
//     holds no variables of its own. "x" resolves to an unsigned
//     IntTypespec.
//   - Sec 18.13.1: "The number shall be unsigned." The right-hand side of
//     "x = $urandom();" is a call of the system function declared as
//     "function int unsigned $urandom [ (int seed ) ] ;".
//   - The whole file is legal SV; zero compiler diagnostics are expected.
//
// Not checked:
//   - Any actual runtime $urandom()/return-value behavior -- unrunnable
//     by a compiler/elaborator.
//   - vpiFullName on any object (never asserted per the test writing
//     guide; use getName() only).

#include <hlc/Tests/Test.h>

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/int_typespec.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_func_call.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <iostream>

namespace hlc {
class Urandom0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.13.1--urandom_0.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Urandom0Test, MethodDoUrandomExistsWithUnsignedIntReturnAndNoArguments) {
  ASSERT_NE(m_unit, nullptr);
  const hldb::ClassDefn *const a = hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  ASSERT_NE(a, nullptr);

  const hldb::Function *const fn = hldb::findByName<hldb::Function>("do_urandom", a->getMethods());
  ASSERT_NE(fn, nullptr);

  const hldb::IntTypespec *const returnTs = hldb::getActual<hldb::IntTypespec>(fn->getReturn());
  ASSERT_NE(returnTs, nullptr) << "'function int unsigned do_urandom()' should return an IntTypespec";
  EXPECT_FALSE(returnTs->getSigned()) << "Sec 6.11: 'int unsigned' is unsigned";

  EXPECT_EQ(fn->getIODecls(), nullptr) << "'do_urandom()' takes no formal arguments";
}

TEST_F(Urandom0Test, LocalVariableXIsUnsignedInt) {
  ASSERT_NE(m_unit, nullptr);
  const hldb::ClassDefn *const a = hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  ASSERT_NE(a, nullptr);
  const hldb::Function *const fn = hldb::findByName<hldb::Function>("do_urandom", a->getMethods());
  ASSERT_NE(fn, nullptr);

  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", fn->getVariables());
  ASSERT_NE(x, nullptr) << "'int unsigned x;' declares 'x' in the function's own scope";

  const hldb::Begin *const body = fn->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr) << "a multi-statement function body should be wrapped in an implicit Begin";
  EXPECT_TRUE((body->getVariables() == nullptr) || body->getVariables()->empty())
      << "37.12, Note 5: the implicit begin holds statements only";

  const hldb::IntTypespec *const xTs = hldb::getResolvedTypespec<hldb::IntTypespec>(x);
  ASSERT_NE(xTs, nullptr);
  EXPECT_FALSE(xTs->getSigned());
}

// 18.13.1: "The number shall be unsigned.", "function int unsigned $urandom [ (int seed ) ] ;"
TEST_F(Urandom0Test, UrandomReturnsUnsignedInt) {
  ASSERT_NE(m_unit, nullptr);
  const hldb::ClassDefn *const a = hldb::findByDefName<hldb::ClassDefn>("a", m_unit->getClassDefns());
  ASSERT_NE(a, nullptr);
  const hldb::Function *const fn = hldb::findByName<hldb::Function>("do_urandom", a->getMethods());
  ASSERT_NE(fn, nullptr);
  const hldb::Begin *const body = fn->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(body->getStmts()->front());
  ASSERT_NE(assign, nullptr) << "the first statement is 'x = $urandom();'";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), "x");

  const hldb::SysFuncCall *const call = assign->getRhs<hldb::SysFuncCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "$urandom");
  EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty()) << "the seed is omitted";

  const hldb::Function *const urandom = call->getTaskFunc<hldb::Function>();
  ASSERT_NE(urandom, nullptr) << "the call binds to the system function $urandom";
  const hldb::IntTypespec *const result = hldb::getActual<hldb::IntTypespec>(urandom->getReturn());
  ASSERT_NE(result, nullptr) << "$urandom returns an int unsigned";
  EXPECT_FALSE(result->getSigned()) << "18.13.1: the number shall be unsigned";
}

TEST_F(Urandom0Test, CompilerReportsZeroErrors) {
  const hlc::EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
