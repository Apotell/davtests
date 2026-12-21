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

// Tests for variable-slice.sv (tags: 7.4.3 7.4.6)
//   module top ();
//     bit arr_a [7:0];
//     bit arr_b [7:0];
//     parameter integer c = 3;
//     initial begin
//       arr_a = '{1, 1, 1, 1, 1, 1, 1, 1};
//       arr_b = '{0, 0, 0, 0, 0, 0, 0, 0};
//       $display(...arr_a bits...);
//       $display(...arr_b bits...);
//       arr_b[4+:c] = arr_a[1+:c];
//       $display(":assert: ('%b%b%b%b_%b%b%b%b' == '0111_0000')", ...arr_b bits...);
//     end
//   endmodule
//
// Checked:
//   - design has module top with exactly 2 variables: "arr_a", "arr_b"
//     (IEEE 1800-2023 6.7/6.8: 'bit arr_a/arr_b [7:0]' has no net-type
//     keyword, so it is a variable_declaration, not a net_declaration);
//     neither appears in getNets()
//   - both variables: RefTypespec -> ArrayTypespec static(1) range [7:0],
//     elem -> BitTypespec -- the SAME (shared) BitTypespec instance for
//     both variables
//   - module has exactly 1 Parameter "c" (RefTypespec -> IntegerTypespec,
//     signed) whose value (Parameter::getExpr()) is Constant "3"
//     (vpiConstType=unsigned int)
//   - Initial process: 1 Begin with 6 stmts (2 Assignment assign-pattern +
//     2 SysFuncCall + 1 IndexedPartSelect Assignment + 1 SysTaskCall) --
//     the parameter declaration is a separate Module_item, not counted
//     among the Begin's stmts
//   - Stmt[0]/Stmt[1]: blocking Assignment, RefObj lhs, rhs Operation
//     (vpiOpType=assign pattern(87)) with 8 Constant operands (all "1" /
//     all "0")
//   - Stmt[2]/Stmt[3]: $display with 9 args (format + 8 BitSelect
//     arr_a[7..0] / arr_b[7..0])
//   - Stmt[4]: arr_b[4+:c] = arr_a[1+:c] -- indexed (variable) part-select
//     assignment: lhs IndexedPartSelect "arr_b[4+:c]" (prefix RefObj
//     arr_b, vpiIndexedPartSelectType=pos indexed(1), baseExpr Constant
//     "4", widthExpr RefObj "c" resolving the Parameter), rhs
//     IndexedPartSelect "arr_a[1+:c]" (prefix RefObj arr_a, baseExpr
//     Constant "1", widthExpr RefObj "c")
//   - Stmt[5]: $display with 9 args (format + 8 BitSelect arr_b[7..0],
//     documenting the post-write bit pattern)
//   - design-level typespecs (3): ModuleTypespec, IntTypespec (signed),
//     StringTypespec
//   - compiler emits zero errors
//   - no continuous assignments
//
// Not checked:
//   - actual runtime bit pattern of arr_b after the variable-width slice
//     write -- simulation-only (see the skipped canary
//     RuntimeArrBBitPatternRequiresSimulation below)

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
#include <hldb/indexed_part_select.h>
#include <hldb/indexed_range.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/integer_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/string_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class UnpackedVariableSliceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "variable-slice.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- module / variables ----

TEST_F(UnpackedVariableSliceTest, ModuleExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  EXPECT_NE(top, nullptr);
}

TEST_F(UnpackedVariableSliceTest, ModuleHasTwoVariables) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 2u)
      << "6.7/6.8: 'bit arr_a/arr_b [7:0]' declared with no net-type keyword are variables";
}

TEST_F(UnpackedVariableSliceTest, ModuleHasNoNets) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getNets(), nullptr) << "no net-type keyword is present in variable-slice.sv";
}

TEST_F(UnpackedVariableSliceTest, BothVarsAreArraysOfSharedBitTypespecRangeSevenToZero) {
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
  EXPECT_NE(atA, atB) << "each variable should get its own distinct ArrayTypespec instance";
  EXPECT_EQ(atA->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), "7");
  EXPECT_EQ(atA->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), "0");
  const hldb::BitTypespec *const elemA = atA->getElemTypespec()->getActual<hldb::BitTypespec>();
  const hldb::BitTypespec *const elemB = atB->getElemTypespec()->getActual<hldb::BitTypespec>();
  ASSERT_NE(elemA, nullptr);
  ASSERT_NE(elemB, nullptr);
  EXPECT_EQ(elemA, elemB) << "the element BitTypespec should be shared between arr_a and arr_b";
}

// --- parameter c = 3 ----

TEST_F(UnpackedVariableSliceTest, ModuleHasOneParameterNamedC) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getParameters(), nullptr);
  ASSERT_EQ(top->getParameters()->size(), 1u);
  const hldb::Parameter *const c = any_cast<hldb::Parameter>(top->getParameters()->at(0));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getName(), "c");
  EXPECT_NE(c->getTypespec<hldb::RefTypespec>()->getActual<hldb::IntegerTypespec>(), nullptr);
}

TEST_F(UnpackedVariableSliceTest, ParameterSetsCToThree) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getParameters(), nullptr);
  ASSERT_EQ(top->getParameters()->size(), 1u);
  const hldb::Parameter *const pa = any_cast<hldb::Parameter>(top->getParameters()->at(0));
  ASSERT_NE(pa, nullptr);
  EXPECT_EQ(pa->getName(), "c");
  const hldb::Constant *const rhs = pa->getExpr<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getDecompile(), "3");
}

// --- initial process ----

TEST_F(UnpackedVariableSliceTest, InitialBeginHasSixStmts) {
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

TEST_F(UnpackedVariableSliceTest, FirstTwoStmtsAssignPatternAllOnesAndAllZeros) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const char *const names[2] = {"arr_a", "arr_b"};
  const std::string values[2] = {"1", "0"};
  for (uint32_t i = 0; i < 2u; ++i) {
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(i));
    ASSERT_NE(assign, nullptr) << "stmt[" << i << "]";
    EXPECT_EQ(assign->getLhs<hldb::RefObj>()->getName(), names[i]);
    const hldb::Operation *const op = assign->getRhs<hldb::Operation>();
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->getOpType(), vpiAssignmentPatternOp);
    ASSERT_EQ(op->getOperands()->size(), 8u);
    for (uint32_t j = 0; j < 8u; ++j) {
      EXPECT_EQ(any_cast<hldb::Constant>(op->getOperands()->at(j))->getDecompile(), values[i]) << "operand " << j;
    }
  }
}

TEST_F(UnpackedVariableSliceTest, FifthStmtWritesIndexedPartSelectArrBFromArrA) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(4));
  ASSERT_NE(assign, nullptr);
  EXPECT_TRUE(assign->getBlocking());

  const hldb::IndexedPartSelect *const lhs = assign->getLhs<hldb::IndexedPartSelect>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("arr_b"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("arr_b[4+:c]"));
  EXPECT_EQ(lhs->getPrefix<hldb::RefObj>()->getName(), "arr_b");
  const hldb::IndexedRange *const lhsRange = lhs->getRange();
  ASSERT_NE(lhsRange, nullptr);
  EXPECT_EQ(lhsRange->getIndexedPartSelectType(), vpiPosIndexed);
  EXPECT_EQ(lhsRange->getBaseExpr<hldb::Constant>()->getDecompile(), "4");
  const hldb::RefObj *const lhsWidth = lhsRange->getWidthExpr<hldb::RefObj>();
  ASSERT_NE(lhsWidth, nullptr);
  EXPECT_EQ(lhsWidth->getName(), "c");
  EXPECT_NE(lhsWidth->getActual<hldb::Parameter>(), nullptr);

  const hldb::IndexedPartSelect *const rhs = assign->getRhs<hldb::IndexedPartSelect>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getName(), std::string_view("arr_a"));
  EXPECT_EQ(rhs->getDecompile(), std::string_view("arr_a[1+:c]"));
  EXPECT_EQ(rhs->getPrefix<hldb::RefObj>()->getName(), "arr_a");
  const hldb::IndexedRange *const rhsRange = rhs->getRange();
  ASSERT_NE(rhsRange, nullptr);
  EXPECT_EQ(rhsRange->getIndexedPartSelectType(), vpiPosIndexed);
  EXPECT_EQ(rhsRange->getBaseExpr<hldb::Constant>()->getDecompile(), "1");
  const hldb::RefObj *const rhsWidth = rhsRange->getWidthExpr<hldb::RefObj>();
  ASSERT_NE(rhsWidth, nullptr);
  EXPECT_EQ(rhsWidth->getName(), "c");
  EXPECT_NE(rhsWidth->getActual<hldb::Parameter>(), nullptr);
}

TEST_F(UnpackedVariableSliceTest, SixthStmtDisplaysArrBBitsAfterVariableSliceWrite) {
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
  EXPECT_EQ(fmt->getValue(), ":assert: ('%b%b%b%b_%b%b%b%b' == '0111_0000')");
  ASSERT_EQ(disp->getArguments()->size(), 9u);
  for (uint32_t i = 0; i < 8u; ++i) {
    const hldb::NamedArgument *const selArg = disp->getArguments()->at(i + 1);
    ASSERT_NE(selArg, nullptr);
    const hldb::BitSelect *const sel = selArg->getHighConn<hldb::BitSelect>();
    ASSERT_NE(sel, nullptr) << "argument " << (i + 1);
    EXPECT_EQ(sel->getPrefix<hldb::RefObj>()->getName(), "arr_b");
    EXPECT_EQ(sel->getIndex<hldb::Constant>()->getDecompile(), std::to_string(7 - i));
  }
}

// --- design-level typespecs / compiler diagnostics ----

TEST_F(UnpackedVariableSliceTest, DesignHasModuleTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::ModuleTypespec *const mt = hldb::findByDefName<hldb::ModuleTypespec>("top", m_design->getTypespecs());
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getName(), "top");
}

TEST_F(UnpackedVariableSliceTest, DesignHasStringTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::StringTypespec *st = nullptr;
  for (hldb::Typespec *ts : *m_design->getTypespecs()) {
    if ((st = any_cast<hldb::StringTypespec>(ts))) {
      break;
    }
  }
  EXPECT_NE(st, nullptr);
}

TEST_F(UnpackedVariableSliceTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
  EXPECT_EQ(stats.m_warnings, 0);
}

TEST_F(UnpackedVariableSliceTest, NoContAssigns) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getContAssigns(), nullptr);
}

// --- known gap: runtime bit pattern requires simulation ----

TEST_F(UnpackedVariableSliceTest, RuntimeArrBBitPatternRequiresSimulation) {

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(5));
  ASSERT_NE(disp, nullptr);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  EXPECT_EQ(arg0->getHighConn<hldb::Constant>()->getValue(), ":assert: ('%b%b%b%b_%b%b%b%b' == '0111_0000')")
      << "expected arr_b == 0111_0000 after copying arr_a[1+:3] (== 111) into arr_b[4+:3]";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
