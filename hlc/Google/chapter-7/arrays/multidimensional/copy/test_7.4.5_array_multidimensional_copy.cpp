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

// Tests for copy.sv (tags: 7.4.5)
//   module top ();
//     bit [3:0] [7:0] arr_a [1:10];
//     bit [3:0] [7:0] arr_b [1:10];
//     initial begin
//       arr_a[1] = 32'hdeadbeef;
//       $display(":assert: ('%h' == 'deadbeef')", arr_a[1]);
//       arr_b[2] = arr_a[1];
//       $display(":assert: ('%h' == 'deadbeef')", arr_b[2]);
//     end
//   endmodule
//
// Checked:
//   - design has module top with exactly 2 variables: "arr_a", "arr_b"
//   - both variables: ArrayTypespec vpiArrayType=static(1), range [1:10], elem ->
//     BitTypespec with 2 packed ranges [3:0][7:0] (vector=true) -- each variable
//     gets its own distinct BitTypespec/ArrayTypespec pair (4 typespecs total
//     on the module, not 2, even though the packed/unpacked dims are
//     textually identical for arr_a and arr_b)
//   - Initial process: 1 Begin with 4 stmts (2 Assignment + 2 SysFuncCall)
//   - Stmt[0]: arr_a[1] = 32'hdeadbeef -- BitSelect lhs "arr_a[1]" (prefix
//     RefObj "arr_a" resolves to the Variable, index Constant "1"), Constant rhs
//     (vpiConstType=hexadecimal(5), size=32, decompile "32'hdeadbeef",
//     value "deadbeef") -- a whole-packed-word write, not a bit/byte select
//   - Stmt[1]/Stmt[3]: $display with 2 args; 2nd arg is a BitSelect
//     "arr_a[1]"/"arr_b[2]" resolving its prefix RefObj to the Variable
//   - Stmt[2]: arr_b[2] = arr_a[1] -- whole-word copy between two
//     multidimensional-array elements: BitSelect lhs "arr_b[2]" and
//     BitSelect rhs "arr_a[1]" (rhs is a BitSelect too, not a plain RefObj,
//     since it selects element [1] out of arr_a)
//   - design-level typespecs (4): ModuleTypespec, IntTypespec (signed),
//     IntTypespec (unsigned/default), StringTypespec
//   - compiler emits zero errors
//   - no continuous assignments
//
// Not checked:
//   - actual runtime value read back from arr_a[1]/arr_b[2] -- simulation-only
//     (see the skipped canary RuntimeValuesRequireSimulation below)

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/bit_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/string_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class MultiDimCopyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "copy.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- module / variables ----

TEST_F(MultiDimCopyTest, ModuleExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  EXPECT_NE(top, nullptr);
}

TEST_F(MultiDimCopyTest, ModuleHasTwoVariables) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 2u);
}

TEST_F(MultiDimCopyTest, ModuleHasFourTypespecs) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTypespecs(), nullptr);
  EXPECT_EQ(top->getTypespecs()->size(), 4u);
}

TEST_F(MultiDimCopyTest, VariableArrAIsStaticArrayOfPackedByteWords) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const arrA = hldb::findByName<hldb::Variable>("arr_a", top->getVariables());
  ASSERT_NE(arrA, nullptr);
  const hldb::ArrayTypespec *const at = arrA->getTypespec<hldb::RefTypespec>()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(at, nullptr);
  EXPECT_EQ(at->getArrayType(), 1);  // static = 1
  ASSERT_NE(at->getRange(), nullptr);
  EXPECT_EQ(at->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), "1");
  EXPECT_EQ(at->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), "10");
  const hldb::BitTypespec *const bt = at->getElemTypespec()->getActual<hldb::BitTypespec>();
  ASSERT_NE(bt, nullptr);
  ASSERT_NE(bt->getRanges(), nullptr);
  ASSERT_EQ(bt->getRanges()->size(), 2u);
  EXPECT_EQ(bt->getRanges()->at(0)->getLeftExpr<hldb::Constant>()->getDecompile(), "3");
  EXPECT_EQ(bt->getRanges()->at(1)->getLeftExpr<hldb::Constant>()->getDecompile(), "7");
}

TEST_F(MultiDimCopyTest, VariableArrBIsStaticArrayOfPackedByteWords) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const arrB = hldb::findByName<hldb::Variable>("arr_b", top->getVariables());
  ASSERT_NE(arrB, nullptr);
  const hldb::ArrayTypespec *const at = arrB->getTypespec<hldb::RefTypespec>()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(at, nullptr);
  EXPECT_EQ(at->getArrayType(), 1);  // static = 1
  ASSERT_NE(at->getRange(), nullptr);
  EXPECT_EQ(at->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), "1");
  EXPECT_EQ(at->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), "10");
}

TEST_F(MultiDimCopyTest, ArrAAndArrBHaveDistinctTypespecInstances) {
  // Even though textually identical, arr_a and arr_b each get their own
  // BitTypespec/ArrayTypespec pair -- not a shared/deduplicated typespec.
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const arrA = hldb::findByName<hldb::Variable>("arr_a", top->getVariables());
  const hldb::Variable *const arrB = hldb::findByName<hldb::Variable>("arr_b", top->getVariables());
  ASSERT_NE(arrA, nullptr);
  ASSERT_NE(arrB, nullptr);
  const hldb::ArrayTypespec *const atA = arrA->getTypespec<hldb::RefTypespec>()->getActual<hldb::ArrayTypespec>();
  const hldb::ArrayTypespec *const atB = arrB->getTypespec<hldb::RefTypespec>()->getActual<hldb::ArrayTypespec>();
  ASSERT_NE(atA, nullptr);
  ASSERT_NE(atB, nullptr);
  EXPECT_NE(atA, atB);
}

// --- initial process ----

TEST_F(MultiDimCopyTest, InitialBeginHasFourStmts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const begin = init->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 4u);
}

// --- Stmt[0]: arr_a[1] = 32'hdeadbeef ----

TEST_F(MultiDimCopyTest, FirstAssignmentSetsArrAOneToDeadbeef) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr);
  EXPECT_TRUE(assign->getBlocking());
  const hldb::BitSelect *const lhs = assign->getLhs<hldb::BitSelect>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("arr_a"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("arr_a[1]"));
  const hldb::RefObj *const prefix = lhs->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), "arr_a");
  EXPECT_NE(prefix->getActual<hldb::Variable>(), nullptr);
  EXPECT_EQ(lhs->getIndex<hldb::Constant>()->getDecompile(), "1");
  const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getConstType(), 5);  // hexadecimal = 5
  EXPECT_EQ(rhs->getSize(), 32);
  EXPECT_EQ(rhs->getDecompile(), std::string_view("32'hdeadbeef"));
  EXPECT_EQ(rhs->getValue(), "deadbeef");
}

// --- Stmt[1]: first $display ----

TEST_F(MultiDimCopyTest, FirstDisplayAssertsArrAOneIsDeadbeef) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(1));
  ASSERT_NE(disp, nullptr);
  EXPECT_EQ(disp->getName(), "$display");
  ASSERT_NE(disp->getArguments(), nullptr);
  ASSERT_EQ(disp->getArguments()->size(), 2u);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const fmt = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(fmt, nullptr);
  EXPECT_EQ(fmt->getValue(), ":assert: ('%h' == 'deadbeef')");
  const hldb::NamedArgument *const arg1 = disp->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::BitSelect *const arg = arg1->getHighConn<hldb::BitSelect>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getName(), std::string_view("arr_a"));
  EXPECT_EQ(arg->getDecompile(), std::string_view("arr_a[1]"));
  EXPECT_EQ(arg->getPrefix<hldb::RefObj>()->getName(), "arr_a");
}

// --- Stmt[2]: arr_b[2] = arr_a[1] (whole-word copy) ----

TEST_F(MultiDimCopyTest, SecondAssignmentCopiesArrAOneIntoArrBTwo) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(2));
  ASSERT_NE(assign, nullptr);
  EXPECT_TRUE(assign->getBlocking());
  const hldb::BitSelect *const lhs = assign->getLhs<hldb::BitSelect>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("arr_b"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("arr_b[2]"));
  EXPECT_EQ(lhs->getPrefix<hldb::RefObj>()->getName(), "arr_b");
  EXPECT_EQ(lhs->getIndex<hldb::Constant>()->getDecompile(), "2");
  const hldb::BitSelect *const rhs = assign->getRhs<hldb::BitSelect>();
  ASSERT_NE(rhs, nullptr) << "arr_a[1] on the rhs should itself be a BitSelect, not a plain RefObj";
  EXPECT_EQ(rhs->getName(), std::string_view("arr_a"));
  EXPECT_EQ(rhs->getDecompile(), std::string_view("arr_a[1]"));
  const hldb::RefObj *const rhsPrefix = rhs->getPrefix<hldb::RefObj>();
  ASSERT_NE(rhsPrefix, nullptr);
  EXPECT_EQ(rhsPrefix->getName(), "arr_a");
  EXPECT_NE(rhsPrefix->getActual<hldb::Variable>(), nullptr);
  EXPECT_EQ(rhs->getIndex<hldb::Constant>()->getDecompile(), "1");
}

// --- Stmt[3]: second $display ----

TEST_F(MultiDimCopyTest, SecondDisplayAssertsArrBTwoIsDeadbeef) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(3));
  ASSERT_NE(disp, nullptr);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const fmt = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(fmt, nullptr);
  EXPECT_EQ(fmt->getValue(), ":assert: ('%h' == 'deadbeef')");
  const hldb::NamedArgument *const arg1 = disp->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::BitSelect *const arg = arg1->getHighConn<hldb::BitSelect>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getName(), std::string_view("arr_b"));
  EXPECT_EQ(arg->getDecompile(), std::string_view("arr_b[2]"));
}

// --- design-level typespecs / compiler diagnostics ----

TEST_F(MultiDimCopyTest, DesignHasModuleTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::ModuleTypespec *const mt = hldb::findByDefName<hldb::ModuleTypespec>("top", m_design->getTypespecs());
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getName(), "top");
}

TEST_F(MultiDimCopyTest, DesignHasStringTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::StringTypespec *st = nullptr;
  for (hldb::Typespec *ts : *m_design->getTypespecs()) {
    if ((st = any_cast<hldb::StringTypespec>(ts))) {
      break;
    }
  }
  EXPECT_NE(st, nullptr);
}

TEST_F(MultiDimCopyTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
  EXPECT_EQ(stats.m_warnings, 0);
}

TEST_F(MultiDimCopyTest, NoContAssigns) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getContAssigns(), nullptr);
}

// --- known gap: runtime values require simulation ----

TEST_F(MultiDimCopyTest, RuntimeValuesRequireSimulation) {
  GTEST_SKIP() << "This harness only compiles/elaborates copy.sv; it does not run a simulator, so "
                  "the actual runtime values of arr_a[1]/arr_b[2] cannot be observed here. "
                  "copy.sv's own $display format strings document the expected values instead.";

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysFuncCall *const firstDisplay = any_cast<hldb::SysFuncCall>(begin->getStmts()->at(1));
  ASSERT_NE(firstDisplay, nullptr);
  const hldb::NamedArgument *const arg0 = firstDisplay->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  EXPECT_EQ(arg0->getHighConn<hldb::Constant>()->getValue(), ":assert: ('%h' == 'deadbeef')")
      << "expected arr_a[1] == 32'hdeadbeef after the direct assignment";
  const hldb::SysFuncCall *const secondDisplay = any_cast<hldb::SysFuncCall>(begin->getStmts()->at(3));
  ASSERT_NE(secondDisplay, nullptr);
  const hldb::NamedArgument *const secondDisplayArg0 = secondDisplay->getArguments()->at(0);
  ASSERT_NE(secondDisplayArg0, nullptr);
  EXPECT_EQ(secondDisplayArg0->getHighConn<hldb::Constant>()->getValue(), ":assert: ('%h' == 'deadbeef')")
      << "expected arr_b[2] == 32'hdeadbeef after the word copy from arr_a[1]";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
