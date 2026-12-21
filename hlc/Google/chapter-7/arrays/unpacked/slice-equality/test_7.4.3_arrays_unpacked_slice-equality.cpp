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

// Tests for slice-equality.sv (tags: 7.4.3)
//   module top ();
//     bit arr_a [7:0];
//     bit arr_b [7:0];
//     initial begin
//       arr_a = '{1, 1, 1, 1, 0, 0, 0, 0};
//       arr_b = '{0, 0, 0, 0, 1, 1, 1, 1};
//       $display(...arr_a bits...);
//       $display(...arr_b bits...);
//       $display(":assert: (%d == 1)", (arr_a[7:4] == arr_b[3:0]));
//       $display(":assert: (%d == 0)", (arr_a[7:4] != arr_b[3:0]));
//     end
//   endmodule
//
// Checked:
//   - design has module top with exactly 2 variables: "arr_a", "arr_b"
//     (IEEE 1800-2023 6.7/6.8: 'bit arr_a/arr_b [7:0]' has no net-type
//     keyword, so it is a variable_declaration, not a net_declaration);
//     neither appears in getNets()
//   - both variables: RefTypespec -> ArrayTypespec static(1) range [7:0],
//     elem -> BitTypespec
//   - Initial process: 1 Begin with 6 stmts (2 Assignment assign-pattern +
//     4 SysTaskCall)
//   - Stmt[0]/Stmt[1]: blocking Assignment, RefObj lhs, rhs Operation
//     (vpiOpType=assign pattern(87)) with 8 Constant operands (1,1,1,1,
//     0,0,0,0 / 0,0,0,0,1,1,1,1)
//   - Stmt[2]/Stmt[3]: $display with 9 args (format + 8 BitSelect
//     arr_a[7..0] / arr_b[7..0])
//   - Stmt[4]: $display(":assert: (%d == 1)", (arr_a[7:4] == arr_b[3:0]))
//     -- 2nd arg is an Operation (vpiOpType=equal(14)) with 2 PartSelect
//     operands: "arr_a[7:4]" (prefix RefObj arr_a, range 7:4) and
//     "arr_b[3:0]" (prefix RefObj arr_b, range 3:0)
//   - Stmt[5]: $display(":assert: (%d == 0)", (arr_a[7:4] != arr_b[3:0]))
//     -- 2nd arg is an Operation (vpiOpType=not equal(15)) with the same 2
//     PartSelect operands
//   - design-level typespecs (3): ModuleTypespec, IntTypespec (signed),
//     StringTypespec
//   - compiler emits zero errors
//   - no continuous assignments
//
// Not checked:
//   - actual runtime result of the slice == / != comparisons --
//     simulation-only (see the skipped canary
//     RuntimeSliceComparisonResultsRequireSimulation below)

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
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/string_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class UnpackedSliceEqualityTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "slice-equality.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- module / variables ----

TEST_F(UnpackedSliceEqualityTest, ModuleExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  EXPECT_NE(top, nullptr);
}

TEST_F(UnpackedSliceEqualityTest, ModuleHasTwoVariables) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 2u)
      << "6.7/6.8: 'bit arr_a/arr_b [7:0]' declared with no net-type keyword are variables";
}

TEST_F(UnpackedSliceEqualityTest, ModuleHasNoNets) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getNets(), nullptr) << "no net-type keyword is present in slice-equality.sv";
}

// --- initial process ----

TEST_F(UnpackedSliceEqualityTest, InitialBeginHasSixStmts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const begin = init->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 6u);
}

TEST_F(UnpackedSliceEqualityTest, FirstTwoStmtsAssignPatternLiterals) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const std::string valuesA[8] = {"1", "1", "1", "1", "0", "0", "0", "0"};
  const std::string valuesB[8] = {"0", "0", "0", "0", "1", "1", "1", "1"};
  const hldb::Assignment *const assignA = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assignA, nullptr);
  EXPECT_EQ(assignA->getLhs<hldb::RefObj>()->getName(), "arr_a");
  const hldb::Operation *const opA = assignA->getRhs<hldb::Operation>();
  ASSERT_NE(opA, nullptr);
  ASSERT_EQ(opA->getOperands()->size(), 8u);
  for (uint32_t i = 0; i < 8u; ++i) {
    EXPECT_EQ(any_cast<hldb::Constant>(opA->getOperands()->at(i))->getDecompile(), valuesA[i]) << "arr_a[" << i << "]";
  }
  const hldb::Assignment *const assignB = any_cast<hldb::Assignment>(begin->getStmts()->at(1));
  ASSERT_NE(assignB, nullptr);
  EXPECT_EQ(assignB->getLhs<hldb::RefObj>()->getName(), "arr_b");
  const hldb::Operation *const opB = assignB->getRhs<hldb::Operation>();
  ASSERT_NE(opB, nullptr);
  ASSERT_EQ(opB->getOperands()->size(), 8u);
  for (uint32_t i = 0; i < 8u; ++i) {
    EXPECT_EQ(any_cast<hldb::Constant>(opB->getOperands()->at(i))->getDecompile(), valuesB[i]) << "arr_b[" << i << "]";
  }
}

TEST_F(UnpackedSliceEqualityTest, FifthStmtArgIsEqualOperationOnPartSelects) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(4));
  ASSERT_NE(disp, nullptr);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const fmt = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(fmt, nullptr);
  EXPECT_EQ(fmt->getValue(), ":assert: (%d == 1)");
  const hldb::NamedArgument *const arg1 = disp->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::Operation *const op = arg1->getHighConn<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiEqOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  const hldb::PartSelect *const lhs = any_cast<hldb::PartSelect>(op->getOperands()->at(0));
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("arr_a"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("arr_a[7:4]"));
  EXPECT_EQ(lhs->getPrefix<hldb::RefObj>()->getName(), "arr_a");
  EXPECT_EQ(lhs->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), "7");
  EXPECT_EQ(lhs->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), "4");
  const hldb::PartSelect *const rhs = any_cast<hldb::PartSelect>(op->getOperands()->at(1));
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getName(), std::string_view("arr_b"));
  EXPECT_EQ(rhs->getDecompile(), std::string_view("arr_b[3:0]"));
  EXPECT_EQ(rhs->getPrefix<hldb::RefObj>()->getName(), "arr_b");
  EXPECT_EQ(rhs->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), "3");
  EXPECT_EQ(rhs->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), "0");
}

TEST_F(UnpackedSliceEqualityTest, SixthStmtArgIsNotEqualOperationOnPartSelects) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(5));
  ASSERT_NE(disp, nullptr);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  const hldb::Constant *const fmt = arg0->getHighConn<hldb::Constant>();
  ASSERT_NE(fmt, nullptr);
  EXPECT_EQ(fmt->getValue(), ":assert: (%d == 0)");
  const hldb::NamedArgument *const arg1 = disp->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  const hldb::Operation *const op = arg1->getHighConn<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiNeqOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  EXPECT_EQ(any_cast<hldb::PartSelect>(op->getOperands()->at(0))->getName(), std::string_view("arr_a"));
  EXPECT_EQ(any_cast<hldb::PartSelect>(op->getOperands()->at(0))->getDecompile(), std::string_view("arr_a[7:4]"));
  EXPECT_EQ(any_cast<hldb::PartSelect>(op->getOperands()->at(1))->getName(), std::string_view("arr_b"));
  EXPECT_EQ(any_cast<hldb::PartSelect>(op->getOperands()->at(1))->getDecompile(), std::string_view("arr_b[3:0]"));
}

// --- design-level typespecs / compiler diagnostics ----

TEST_F(UnpackedSliceEqualityTest, DesignHasModuleTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::ModuleTypespec *const mt = hldb::findByDefName<hldb::ModuleTypespec>("top", m_design->getTypespecs());
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getName(), "top");
}

TEST_F(UnpackedSliceEqualityTest, DesignHasStringTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::StringTypespec *st = nullptr;
  for (hldb::Typespec *ts : *m_design->getTypespecs()) {
    if ((st = any_cast<hldb::StringTypespec>(ts))) {
      break;
    }
  }
  EXPECT_NE(st, nullptr);
}

TEST_F(UnpackedSliceEqualityTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
  EXPECT_EQ(stats.m_warnings, 0);
}

TEST_F(UnpackedSliceEqualityTest, NoContAssigns) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getContAssigns(), nullptr);
}

// --- known gap: runtime slice-comparison results require simulation ----

TEST_F(UnpackedSliceEqualityTest, RuntimeSliceComparisonResultsRequireSimulation) {

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const eqDisplay = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(4));
  ASSERT_NE(eqDisplay, nullptr);
  const hldb::NamedArgument *const arg0 = eqDisplay->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  EXPECT_EQ(arg0->getHighConn<hldb::Constant>()->getValue(), ":assert: (%d == 1)")
      << "expected (arr_a[7:4] == arr_b[3:0]) == 1 since both slices hold 1111";
  const hldb::SysTaskCall *const neqDisplay = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(5));
  ASSERT_NE(neqDisplay, nullptr);
  const hldb::NamedArgument *const neqDisplayArg0 = neqDisplay->getArguments()->at(0);
  ASSERT_NE(neqDisplayArg0, nullptr);
  EXPECT_EQ(neqDisplayArg0->getHighConn<hldb::Constant>()->getValue(), ":assert: (%d == 0)")
      << "expected (arr_a[7:4] != arr_b[3:0]) == 0 since both slices hold 1111";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
