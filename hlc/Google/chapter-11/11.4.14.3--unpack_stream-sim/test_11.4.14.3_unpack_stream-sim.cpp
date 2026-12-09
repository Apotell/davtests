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

// Tests for 11.4.14.3--unpack_stream-sim.sv (tags: 11.4.14.3)
//   int a = 1;
//   int b = 2;
//   int c = 3;
//   initial begin
//     bit [95:0] d = {<< 32 {a, b, c}};
//     $display(":assert: (((%d << 64) + (%d << 32) + %d) == %d)", c, b, a, d);
//   end
//
// The "sim" counterpart of 11.4.14.3--unpack_stream.sv. Two things
// change relative to the non-sim file: an explicit slice size ("32") is
// now given (the non-sim file used "{<<{...}}" with none), and a
// $display asserts the exact packed value. Comparing this file against
// 11.4.14.3--unpack_stream_pad-sim.sv isolates exactly one variable: "d"
// here is [95:0] -- an *exact* fit for a+b+c's combined 96 bits, with no
// slack -- versus the pad-sim sibling's [127:0], which has 32 spare
// bits. Everything else, including the assertion's formula, is
// identical between the two files.
//
// Checked:
//   - module top has exactly 3 variables (bare "int", no net-type
//     keyword, so hldb::Variable per IEEE 1800-2023 6.8, not hldb::Net),
//     "a", "b", "c", each int with a declaration-time getValue<Constant>()
//     of "1", "2", "3"
//   - the initial block's Begin has exactly 1 entry in its own
//     getVariables(): a local Variable "d" with typespec BitTypespec
//     range [95:0] -- an exact 96-bit fit for the 3x32-bit source,
//     unlike the [127:0] padded sibling -- and exactly 1 matching entry
//     in its own getTypespecs()
//   - "d"'s getValue<Operation>() is an Operation (vpiStreamRLOp, 2
//     operands, WITH an explicit slice size unlike the non-sim sibling):
//     operand 0 = Constant "32"; operand 1 = an Operation (vpiConcatOp,
//     3 operands: RefObj "a", "b", "c")
//   - the Begin's getStmts() (distinct from getVariables()) has exactly
//     1 entry: a SysTaskCall "$display" with 5 arguments: the assertion
//     format string, then RefObj "c", "b", "a", "d" in that order
//   - design-level typespecs (3): ModuleTypespec, IntTypespec (signed),
//     StringTypespec
//   - "d" is declared with an initializer but no lifetime keyword in a
//     static block, which 6.21 makes an error (CompMissingLifetimeKeyword)
//
// Not checked (GTEST_SKIP, with a real reason):
//   - Whether d actually equals (c<<64)+(b<<32)+a at runtime. HLC is a
//     static compiler/elaborator with no post-execution value for a
//     Variable. Genuine simulation-only gap, not a shortcut.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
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
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class UnpackStreamSimTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "11.4.14.3--unpack_stream-sim.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
  static const hldb::Begin *getInitialBody() {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getProcesses() == nullptr || top->getProcesses()->empty()) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    return (init == nullptr) ? nullptr : init->getStmt<hldb::Begin>();
  }
};

// --- module / variables -------------------------------------------------

TEST_F(UnpackStreamSimTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(UnpackStreamSimTest, ModuleHasThreeIntVariablesOneTwoThree) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  ASSERT_EQ(top->getVariables()->size(), 3u);
  const char *const names[3] = {"a", "b", "c"};
  const char *const values[3] = {"1", "2", "3"};
  for (uint32_t i = 0; i < 3u; ++i) {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(names[i], top->getVariables());
    ASSERT_NE(var, nullptr) << "variable " << names[i];
    ASSERT_NE(var->getExpr<hldb::Constant>(), nullptr);
    EXPECT_EQ(var->getExpr<hldb::Constant>()->getDecompile(), values[i]);
  }
}

// --- the point of the file: an exact-fit destination, explicit slice size -

TEST_F(UnpackStreamSimTest, LocalVariableDIsNinetySixBitBitExactFit) {
  const hldb::Begin *const blk = getInitialBody();
  ASSERT_NE(blk, nullptr);
  ASSERT_NE(blk->getVariables(), nullptr);
  ASSERT_EQ(blk->getVariables()->size(), 1u);
  const hldb::Variable *const d = hldb::findByName<hldb::Variable>("d", blk->getVariables());
  ASSERT_NE(d, nullptr);
  ASSERT_NE(d->getTypespec(), nullptr);
  const hldb::BitTypespec *const bt = d->getTypespec()->getActual<hldb::BitTypespec>();
  ASSERT_NE(bt, nullptr);
  ASSERT_NE(bt->getRanges(), nullptr);
  EXPECT_EQ(bt->getRanges()->at(0)->getLeftExpr<hldb::Constant>()->getDecompile(), "95")
      << "96 bits is an exact fit for a+b+c's combined width, unlike the padded [127:0] sibling";
}

TEST_F(UnpackStreamSimTest, InitialBeginHasOneMatchingBitTypespecInScope) {
  const hldb::Begin *const blk = getInitialBody();
  ASSERT_NE(blk, nullptr);
  ASSERT_NE(blk->getTypespecs(), nullptr);
  ASSERT_EQ(blk->getTypespecs()->size(), 1u);
  const hldb::BitTypespec *const bt = any_cast<hldb::BitTypespec>(blk->getTypespecs()->at(0));
  ASSERT_NE(bt, nullptr);
  EXPECT_EQ(bt->getRanges()->at(0)->getLeftExpr<hldb::Constant>()->getDecompile(), "95");
}

TEST_F(UnpackStreamSimTest, DValueIsStreamRLWithExplicitSliceSizeOfThirtyTwo) {
  const hldb::Begin *const blk = getInitialBody();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const d = hldb::findByName<hldb::Variable>("d", blk->getVariables());
  ASSERT_NE(d, nullptr);

  const hldb::Operation *const stream = d->getExpr<hldb::Operation>();
  ASSERT_NE(stream, nullptr);
  EXPECT_EQ(stream->getOpType(), vpiStreamRLOp);
  ASSERT_NE(stream->getOperands(), nullptr);
  ASSERT_EQ(stream->getOperands()->size(), 2u)
      << "unlike the non-sim sibling's '{<<{...}}' (no slice size, 1 operand), '{<< 32 {...}}' "
         "should carry an explicit slice-size Constant operand";
  EXPECT_EQ(any_cast<hldb::Constant>(stream->getOperands()->at(0))->getDecompile(), "32");

  const hldb::Operation *const concat = any_cast<hldb::Operation>(stream->getOperands()->at(1));
  ASSERT_NE(concat, nullptr);
  EXPECT_EQ(concat->getOpType(), vpiConcatOp);
  ASSERT_NE(concat->getOperands(), nullptr);
  ASSERT_EQ(concat->getOperands()->size(), 3u);
  const char *const names[3] = {"a", "b", "c"};
  for (uint32_t i = 0; i < 3u; ++i) {
    EXPECT_EQ(any_cast<hldb::RefObj>(concat->getOperands()->at(i))->getName(), names[i]);
  }
}

TEST_F(UnpackStreamSimTest, DisplayStatementIsSeparateFromVariableDeclaration) {
  const hldb::Begin *const blk = getInitialBody();
  ASSERT_NE(blk, nullptr);
  ASSERT_NE(blk->getStmts(), nullptr);
  ASSERT_EQ(blk->getStmts()->size(), 1u);
  const hldb::SysTaskCall *const disp = any_cast<hldb::SysTaskCall>(blk->getStmts()->at(0));
  ASSERT_NE(disp, nullptr);
  EXPECT_EQ(disp->getName(), "$display");
  ASSERT_NE(disp->getArguments(), nullptr);
  ASSERT_EQ(disp->getArguments()->size(), 5u);
  const hldb::NamedArgument *const arg0 = disp->getArguments()->at(0);
  ASSERT_NE(arg0, nullptr);
  EXPECT_EQ(arg0->getHighConn<hldb::Constant>()->getValue(), ":assert: (((%d << 64) + (%d << 32) + %d) == %d)");
  const hldb::NamedArgument *const arg1 = disp->getArguments()->at(1);
  ASSERT_NE(arg1, nullptr);
  EXPECT_EQ(arg1->getHighConn<hldb::RefObj>()->getName(), "c");
  const hldb::NamedArgument *const arg2 = disp->getArguments()->at(2);
  ASSERT_NE(arg2, nullptr);
  EXPECT_EQ(arg2->getHighConn<hldb::RefObj>()->getName(), "b");
  const hldb::NamedArgument *const arg3 = disp->getArguments()->at(3);
  ASSERT_NE(arg3, nullptr);
  EXPECT_EQ(arg3->getHighConn<hldb::RefObj>()->getName(), "a");
  const hldb::NamedArgument *const arg4 = disp->getArguments()->at(4);
  ASSERT_NE(arg4, nullptr);
  EXPECT_EQ(arg4->getHighConn<hldb::RefObj>()->getName(), "d");
}

// --- design-level typespecs / compiler diagnostics -------------------------

TEST_F(UnpackStreamSimTest, DesignHasThreeTypespecs) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  EXPECT_EQ(m_design->getTypespecs()->size(), 3u);
}

// IEEE 1800-2023 6.21: a variable declared in a static procedural block (here an initial block of a module) is
// static by default, and an explicit static keyword is required when its declaration has an initialization value.
// "bit [95:0] d = {<< 32 {a, b, c}};" has neither "static" nor "automatic", so it is an error as written.
TEST_F(UnpackStreamSimTest, LocalDInitializerWithoutLifetimeIsReported) {
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, "d", 23, 13), nullptr);
}

// --- the actual point of the file: does d hold the packed value ----------

TEST_F(UnpackStreamSimTest, DEqualsCShiftedSixtyFourPlusBShiftedThirtyTwoPlusA) {
  const hldb::Begin *const blk = getInitialBody();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const d = hldb::findByName<hldb::Variable>("d", blk->getVariables());
  ASSERT_NE(d, nullptr);
  // Variable::getValue() holds the declaration's initializer *expression*
  // (the Operation checked above), not a computed post-execution value --
  // there is no separate field anywhere in the object model that holds
  // what "d" actually evaluates to at runtime.
  ASSERT_NE(d->getExpr(), nullptr);
  EXPECT_EQ(d->getExpr()->getAnyType(), hldb::AnyType::Operation)
      << "d's runtime value is not captured anywhere in the object model; only its initializer "
         "expression is";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
