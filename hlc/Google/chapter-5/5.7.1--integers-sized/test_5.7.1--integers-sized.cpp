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

// Validates that sized integer literals of various bases (binary, decimal,
// hexadecimal) including X/Z values are parsed and stored correctly in HLDB.
//
// SV source (module top):
//   logic  [3:0] a;   logic  [4:0] b;   logic [ 2:0] c;
//   logic [11:0] d;   logic [15:0] e;
//   initial begin
//     a = 4'b1001;  // 4-bit binary
//     b = 5'D3;     // 5-bit decimal (uppercase base letter)
//     c = 3'b01x;   // 3-bit binary with unknown LSB
//     d = 12'hx;    // 12-bit all-unknown hex
//     e = 16'hz;    // 16-bit high-impedance hex
//   end
//
// HLDB stores each RHS as a Constant with:
//   vpiConstType: binary(3) / decimal(1) / hexadecimal(5)
//   vpiSize:      the explicit bit-width from the literal
//   getValue():   the digit string as written (e.g. "1001", "01x", "x", "z")
//   getDecompile(): the full base-prefixed form (e.g. "4'b1001", "5'D3")
//
// Notable: uppercase base letter '5'D3' -> constType decimal (1), decompile
// preserves the original capitalisation "5'D3".
//
// IEEE 1800-2023 Sec 5.7.1: a based literal "shall be composed of up to three
// tokens" (size, base, digits), and "It shall be legal to macro-substitute
// these three tokens." With `define W 8, `define BASE 'h and `define DIGITS FF:
//     f = `W'hFF;     -- the size from a macro
//     g = 8`BASE FF;  -- the base from a macro
//     h = 8'h`DIGITS; -- the digits from a macro
// All three are the 8-bit hex literal FF.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class IntegersSized : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.7.1--integers-sized.hlc"}); }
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

static const hldb::Assignment *getAssignment(const hldb::Design *d, std::size_t index) {
  const hldb::Begin *begin = getBegin(d);
  if (!begin || !begin->getStmts()) return nullptr;
  if (index >= begin->getStmts()->size()) return nullptr;
  return any_cast<const hldb::Assignment *>((*begin->getStmts())[index]);
}

// ----
// Module structure
// ----
TEST_F(IntegersSized, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

TEST_F(IntegersSized, EightVariablesExist) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getVariables(), nullptr);
  EXPECT_EQ(m->getVariables()->size(), 8u)
      << "expected 8 variables: a [3:0], b [4:0], c [2:0], d [11:0], e [15:0], f [7:0], g [7:0], h [7:0]";
}

// `logic` has no net-type keyword, so per IEEE 1800-2023 Sec 6.7/6.8 none of
// a, b, c, d, e must appear in the module's net collection.
TEST_F(IntegersSized, ModuleHasNoNets) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty()) << "bare 'logic' declarations must not appear as Nets";
}

// ----
// Initial block
// ----
TEST_F(IntegersSized, InitialBlockHasBegin) { ASSERT_NE(getBegin(m_design), nullptr); }

TEST_F(IntegersSized, BeginHasEightStatements) {
  const hldb::Begin *const begin = getBegin(m_design);
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 8u);
}

TEST_F(IntegersSized, AllAssignmentsAreBlocking) {
  const hldb::Begin *const begin = getBegin(m_design);
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  for (std::size_t i = 0; i < begin->getStmts()->size(); ++i) {
    const auto *assign = any_cast<const hldb::Assignment *>((*begin->getStmts())[i]);
    ASSERT_NE(assign, nullptr) << "stmt[" << i << "] is not an Assignment";
    EXPECT_TRUE(assign->getBlocking()) << "assignment[" << i << "] should be blocking (=)";
  }
}

// ----
// a = 4'b1001  -- 4-bit binary constant
// ----
TEST_F(IntegersSized, AssignmentA_ConstType) {
  const hldb::Assignment *const assign = getAssignment(m_design, 0);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), 3) << "4'b1001: constType should be binary (3)";
}

TEST_F(IntegersSized, AssignmentA_SizeAndDecompile) {
  const hldb::Assignment *const assign = getAssignment(m_design, 0);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 4);
  EXPECT_EQ(c->getDecompile(), "4'b1001");
}

TEST_F(IntegersSized, AssignmentA_getValue) {
  const hldb::Assignment *const assign = getAssignment(m_design, 0);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getValue(), "1001");
}

// ----
// b = 5'D3  -- 5-bit decimal, uppercase base letter 'D'
// ----
TEST_F(IntegersSized, AssignmentB_ConstType) {
  const hldb::Assignment *const assign = getAssignment(m_design, 1);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  // Uppercase 'D' is accepted; constType is still decimal (1)
  EXPECT_EQ(c->getConstType(), 1) << "5'D3: constType should be decimal (1)";
}

TEST_F(IntegersSized, AssignmentB_SizeAndDecompile) {
  const hldb::Assignment *const assign = getAssignment(m_design, 1);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 5);
  // Decompile preserves the original uppercase base letter
  EXPECT_EQ(c->getDecompile(), "5'D3");
}

TEST_F(IntegersSized, AssignmentB_getValue) {
  const hldb::Assignment *const assign = getAssignment(m_design, 1);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getValue(), "3");
}

// ----
// c = 3'b01x  -- 3-bit binary with unknown (X) LSB
// ----
TEST_F(IntegersSized, AssignmentC_ConstType) {
  const hldb::Assignment *const assign = getAssignment(m_design, 2);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), 3) << "3'b01x: constType should be binary (3)";
}

TEST_F(IntegersSized, AssignmentC_SizeAndDecompile) {
  const hldb::Assignment *const assign = getAssignment(m_design, 2);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 3);
  EXPECT_EQ(c->getDecompile(), "3'b01x");
}

TEST_F(IntegersSized, AssignmentC_getValue) {
  // The 'x' digit is stored as-is in the raw value string
  const hldb::Assignment *const assign = getAssignment(m_design, 2);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getValue(), "01x");
}

// ----
// d = 12'hx  -- 12-bit all-unknown hexadecimal
// ----
TEST_F(IntegersSized, AssignmentD_ConstType) {
  const hldb::Assignment *const assign = getAssignment(m_design, 3);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), 5) << "12'hx: constType should be hexadecimal (5)";
}

TEST_F(IntegersSized, AssignmentD_SizeAndDecompile) {
  const hldb::Assignment *const assign = getAssignment(m_design, 3);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 12);
  EXPECT_EQ(c->getDecompile(), "12'hx");
}

TEST_F(IntegersSized, AssignmentD_getValue) {
  const hldb::Assignment *const assign = getAssignment(m_design, 3);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getValue(), "x");
}

// ----
// e = 16'hz  -- 16-bit high-impedance hexadecimal
// ----
TEST_F(IntegersSized, AssignmentE_ConstType) {
  const hldb::Assignment *const assign = getAssignment(m_design, 4);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), 5) << "16'hz: constType should be hexadecimal (5)";
}

TEST_F(IntegersSized, AssignmentE_SizeAndDecompile) {
  const hldb::Assignment *const assign = getAssignment(m_design, 4);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 16);
  EXPECT_EQ(c->getDecompile(), "16'hz");
}

TEST_F(IntegersSized, AssignmentE_getValue) {
  const hldb::Assignment *const assign = getAssignment(m_design, 4);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getValue(), "z");
}

// ----
// Sec 5.7.1: the size of a based literal may come from a macro.
// f = `W'hFF  -- 8-bit hex FF
// ----
TEST_F(IntegersSized, AssignmentF_MacroSizeIsSubstituted) {
  const hldb::Assignment *const assign = getAssignment(m_design, 5);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiHexConst);
  EXPECT_EQ(c->getSize(), 8) << "the size 8 comes from macro W";
  EXPECT_EQ(c->getValue(), std::string_view("FF"));
}

// ----
// Sec 5.7.1: the base of a based literal may come from a macro.
// g = 8`BASE FF  -- 8-bit hex FF
// ----
TEST_F(IntegersSized, AssignmentG_MacroBaseIsSubstituted) {
  const hldb::Assignment *const assign = getAssignment(m_design, 6);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiHexConst) << "the base 'h comes from macro BASE";
  EXPECT_EQ(c->getSize(), 8);
  EXPECT_EQ(c->getValue(), std::string_view("FF"));
}

// ----
// Sec 5.7.1: the digits of a based literal may come from a macro.
// h = 8'h`DIGITS  -- 8-bit hex FF
// ----
TEST_F(IntegersSized, AssignmentH_MacroDigitsAreSubstituted) {
  const hldb::Assignment *const assign = getAssignment(m_design, 7);
  ASSERT_NE(assign, nullptr);
  const auto *c = assign->getRhs<hldb::Constant>();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiHexConst);
  EXPECT_EQ(c->getSize(), 8);
  EXPECT_EQ(c->getValue(), std::string_view("FF")) << "the digits FF come from macro DIGITS";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
