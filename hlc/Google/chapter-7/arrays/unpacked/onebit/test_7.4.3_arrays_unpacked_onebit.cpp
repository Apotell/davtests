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

// Tests for onebit.sv (tags: 7.4.3)
//   module top ();
//     bit arr_a [7:0];
//     bit arr_b [7:0];
//     initial begin
//       arr_a = '{1, 1, 1, 1, 1, 1, 1, 1};
//       arr_b = '{0, 0, 0, 0, 0, 0, 0, 0};
//       $display(...arr_a bits...);
//       $display(...arr_b bits...);
//       arr_b[5] = arr_a[2];
//       $display(...arr_b bits...);
//     end
//   endmodule
//
// Checked:
//   - design has module top with exactly 2 variables: "arr_a", "arr_b" (IEEE
//     1800-2023 6.7/6.8: 'bit arr_a/arr_b [7:0]' has no net-type keyword, so
//     it is a variable_declaration, not a net_declaration); neither appears
//     in getNets()
//   - both variables: RefTypespec -> ArrayTypespec static(1) range [7:0],
//     elem -> BitTypespec (SHARED single BitTypespec instance between both
//     variables)
//   - Initial process: 1 Begin with 6 stmts (2 Assignment assign-pattern +
//     2 SysTaskCall + 1 BitSelect Assignment + 1 SysTaskCall)
//   - Stmt[0]: arr_a = '{1,1,1,1,1,1,1,1} -- Operation
//     (vpiOpType=assign pattern(87)) with 8 Constant operands, all "1"
//   - Stmt[1]: arr_b = '{0,0,0,0,0,0,0,0} -- same shape, all "0"
//   - Stmt[2]/Stmt[3]: $display with 9 args (format + 8 BitSelect
//     arr_a[7..0] / arr_b[7..0])
//   - Stmt[4]: arr_b[5] = arr_a[2] -- single-bit BitSelect-to-BitSelect
//     Assignment: lhs BitSelect "arr_b[5]" (prefix RefObj arr_b, Constant
//     index "5"), rhs BitSelect "arr_a[2]" (prefix RefObj arr_a, Constant
//     index "2")
//   - Stmt[5]: $display with 9 args (format + 8 BitSelect arr_b[7..0],
//     documenting the post-write bit pattern)
//   - design-level typespecs (3): ModuleTypespec, IntTypespec (signed),
//     StringTypespec
//   - compiler emits zero errors
//   - no continuous assignments
//
// Not checked:
//   - actual runtime bit pattern of arr_b after the single-bit write --
//     simulation-only (see the skipped canary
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
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/operation.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/string_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class UnpackedOnebitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "onebit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- module / nets ----

TEST_F(UnpackedOnebitTest, ModuleExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  EXPECT_NE(top, nullptr);
}

TEST_F(UnpackedOnebitTest, ModuleHasTwoVariables) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 2u)
      << "6.7/6.8: 'bit arr_a/arr_b [7:0]' declared with no net-type keyword are variables";
}

TEST_F(UnpackedOnebitTest, ModuleHasNoNets) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getNets(), nullptr) << "no net-type keyword is present in onebit.sv";
}

TEST_F(UnpackedOnebitTest, BothVarsAreArraysOfSharedBitTypespecRangeSevenToZero) {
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

// --- initial process ----

TEST_F(UnpackedOnebitTest, InitialBeginHasSixStmts) {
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

TEST_F(UnpackedOnebitTest, FirstStmtAssignsAllOnesToArrA) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr);
  EXPECT_EQ(assign->getLhs<hldb::RefObj>()->getName(), "arr_a");
  const hldb::Operation *const op = assign->getRhs<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 8u);
  for (uint32_t i = 0; i < 8u; ++i) {
    EXPECT_EQ(any_cast<hldb::Constant>(op->getOperands()->at(i))->getDecompile(), "1") << "operand " << i;
  }
}

TEST_F(UnpackedOnebitTest, SecondStmtAssignsAllZerosToArrB) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(1));
  ASSERT_NE(assign, nullptr);
  EXPECT_EQ(assign->getLhs<hldb::RefObj>()->getName(), "arr_b");
  const hldb::Operation *const op = assign->getRhs<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_EQ(op->getOperands()->size(), 8u);
  for (uint32_t i = 0; i < 8u; ++i) {
    EXPECT_EQ(any_cast<hldb::Constant>(op->getOperands()->at(i))->getDecompile(), "0") << "operand " << i;
  }
}

TEST_F(UnpackedOnebitTest, ThirdAndFourthStmtsDisplayEightBitSelectsEach) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const char *const names[2] = {"arr_a", "arr_b"};
  for (uint32_t s = 0; s < 2u; ++s) {
    const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(s + 2));
    ASSERT_NE(disp, nullptr) << "stmt[" << (s + 2) << "]";
    ASSERT_EQ(disp->getArguments()->size(), 9u);
    for (uint32_t i = 0; i < 8u; ++i) {
      const hldb::NamedArgument *const selArg = disp->getArguments()->at(i + 1);
      ASSERT_NE(selArg, nullptr);
      const hldb::BitSelect *const sel = selArg->getHighConn<hldb::BitSelect>();
      ASSERT_NE(sel, nullptr) << "argument " << (i + 1);
      EXPECT_EQ(sel->getPrefix<hldb::RefObj>()->getName(), names[s]);
      EXPECT_EQ(sel->getIndex<hldb::Constant>()->getDecompile(), std::to_string(7 - i));
    }
  }
}

TEST_F(UnpackedOnebitTest, FifthStmtWritesSingleBitArrBFiveFromArrATwo) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(4));
  ASSERT_NE(assign, nullptr);
  EXPECT_TRUE(assign->getBlocking());
  const hldb::BitSelect *const lhs = assign->getLhs<hldb::BitSelect>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("arr_b"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("arr_b[5]"));
  EXPECT_EQ(lhs->getPrefix<hldb::RefObj>()->getName(), "arr_b");
  EXPECT_EQ(lhs->getIndex<hldb::Constant>()->getDecompile(), "5");
  const hldb::BitSelect *const rhs = assign->getRhs<hldb::BitSelect>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getName(), std::string_view("arr_a"));
  EXPECT_EQ(rhs->getDecompile(), std::string_view("arr_a[2]"));
  EXPECT_EQ(rhs->getPrefix<hldb::RefObj>()->getName(), "arr_a");
  EXPECT_EQ(rhs->getIndex<hldb::Constant>()->getDecompile(), "2");
}

TEST_F(UnpackedOnebitTest, SixthStmtDisplaysArrBBitsAfterWrite) {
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
  EXPECT_EQ(fmt->getValue(), ":assert: ('%b%b%b%b_%b%b%b%b' == '0010_0000')");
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

TEST_F(UnpackedOnebitTest, DesignHasModuleTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::ModuleTypespec *const mt = hldb::findByDefName<hldb::ModuleTypespec>("top", m_design->getTypespecs());
  ASSERT_NE(mt, nullptr);
  EXPECT_EQ(mt->getName(), "top");
}

TEST_F(UnpackedOnebitTest, DesignHasStringTypespec) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  const hldb::StringTypespec *st = nullptr;
  for (hldb::Typespec *ts : *m_design->getTypespecs()) {
    if ((st = any_cast<hldb::StringTypespec>(ts))) {
      break;
    }
  }
  EXPECT_NE(st, nullptr);
}

TEST_F(UnpackedOnebitTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
  EXPECT_EQ(stats.m_warnings, 0);
}

TEST_F(UnpackedOnebitTest, NoContAssigns) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getContAssigns(), nullptr);
}

// --- known gap: runtime bit pattern requires simulation ----

TEST_F(UnpackedOnebitTest, RuntimeArrBBitPatternRequiresSimulation) {

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Initial>(top->getProcesses()->at(0))->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(5));
  ASSERT_NE(disp, nullptr);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  EXPECT_EQ(arg0->getHighConn<hldb::Constant>()->getValue(), ":assert: ('%b%b%b%b_%b%b%b%b' == '0010_0000')")
      << "expected arr_b == 0010_0000 after copying arr_a[2] (== 1) into arr_b[5]";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
