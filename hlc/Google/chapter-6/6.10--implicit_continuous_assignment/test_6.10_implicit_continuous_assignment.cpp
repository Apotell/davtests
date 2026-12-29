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

// Tests for 6.10--implicit_continuous_assignment.sv (tags: 6.10)
//   module top();
//     wire [3:0] a = 8;  wire [3:0] b = 5;
//     assign c = |(a | b);
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.10 "Implicit declarations",
// p.108, checked before any test code was written):
//   "If an identifier appears on the left-hand side of a continuous
//   assignment statement, and that identifier has not been declared
//   previously ... then an implicit scalar net of default net type
//   SHALL BE ASSUMED." This is a mandatory, legal SystemVerilog
//   behavior, not an error condition -- "c" on the LHS of "assign c =
//   ...;" with no prior declaration is exactly this circumstance. This
//   file has no :should_fail_because: tag -- it is legal per spec.
//
//   HLC builds the definition model: it records what the source declares
//   and does not create a net object for an implicitly declared net. So
//   the model holds no Net "c" and the ContAssign LHS RefObj "c" stays
//   unbound; the two cases at the end assert exactly that.
//
// What is checked:
//   - module top exists, has explicit nets 'a' (wire [3:0], net
//     declaration assignment "8") and 'b' (wire [3:0], net declaration
//     assignment "5"), both vpiWire, vpiNetDeclAssign true, both values
//     vpiIntConst (6.7.1, 10.3.1)
//   - exactly 1 ContAssign: LHS RefObj "c", RHS = vpiUnaryOrOp(
//     vpiBitOrOp(RefObj"a", RefObj"b"))
//   - top has no processes
//   - the definition model holds no Net "c" and the LHS RefObj "c" is
//     unbound (no net is created for an implicit net)
//
// What is NOT checked and why:
//   - the implicit net "c" itself (scalar, default net type wire): not
//     created in the definition model

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ImplicitContinuousAssignmentTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.10--implicit_continuous_assignment.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(ImplicitContinuousAssignmentTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

// ---------------------------------------------------------------------------
// Net declarations -- 'a' and 'b' are explicit; 'c' is implicit (6.10)
// ---------------------------------------------------------------------------
TEST_F(ImplicitContinuousAssignmentTest, TwoExplicitNetsExist) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr) << "module has no nets";
  EXPECT_GE(top->getNets()->size(), 2u) << "at least 'a' and 'b' are formally declared";
}

TEST_F(ImplicitContinuousAssignmentTest, ANetExists) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("a", top->getNets()), nullptr) << "net 'a' not found";
}

TEST_F(ImplicitContinuousAssignmentTest, BNetExists) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("b", top->getNets()), nullptr) << "net 'b' not found";
}

// IEEE 1800-2023 6.7.1, 10.3.1: "wire [3:0] a = 8" is a net declaration assignment.
TEST_F(ImplicitContinuousAssignmentTest, ANetDeclarationAssignmentIsEight) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", top->getNets());
  ASSERT_NE(a, nullptr);
  EXPECT_TRUE(a->getNetDeclAssign()) << "net 'a' has a net declaration assignment";
  const hldb::Constant *const value = a->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "net 'a' has no declaration assignment value";
  EXPECT_EQ(value->getDecompile(), std::string_view("8"));
}

// IEEE 1800-2023 6.7.1, 10.3.1: "wire [3:0] b = 5" is a net declaration assignment.
TEST_F(ImplicitContinuousAssignmentTest, BNetDeclarationAssignmentIsFive) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(b, nullptr);
  EXPECT_TRUE(b->getNetDeclAssign()) << "net 'b' has a net declaration assignment";
  const hldb::Constant *const value = b->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "net 'b' has no declaration assignment value";
  EXPECT_EQ(value->getDecompile(), std::string_view("5"));
}

TEST_F(ImplicitContinuousAssignmentTest, ANetDeclarationAssignmentConstType) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", top->getNets());
  ASSERT_NE(a, nullptr);
  const hldb::Constant *const init = a->getValue<hldb::Constant>();
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(init->getConstType(), vpiIntConst);
}

TEST_F(ImplicitContinuousAssignmentTest, BNetDeclarationAssignmentConstType) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(b, nullptr);
  const hldb::Constant *const init = b->getValue<hldb::Constant>();
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(init->getConstType(), vpiIntConst);
}

TEST_F(ImplicitContinuousAssignmentTest, ANetTypeIsWire) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", top->getNets());
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getNetType(), vpiWire) << "expected vpiNetType wire (1) for 'wire [3:0] a'";
}

TEST_F(ImplicitContinuousAssignmentTest, BNetTypeIsWire) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->getNetType(), vpiWire) << "expected vpiNetType wire (1) for 'wire [3:0] b'";
}

// ---------------------------------------------------------------------------
// Continuous assignment -- assign c = |(a | b)
// ---------------------------------------------------------------------------
TEST_F(ImplicitContinuousAssignmentTest, ContAssignExists) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr) << "module has no continuous assignments";
  EXPECT_EQ(top->getContAssigns()->size(), 1u);
}

TEST_F(ImplicitContinuousAssignmentTest, ContAssignLhsIsC) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::ContAssign *const ca = top->getContAssigns()->at(0);
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "ContAssign LHS is not a RefObj";
  EXPECT_EQ(lhs->getName(), "c");
}

// ---------------------------------------------------------------------------
// RHS expression -- |(a | b): unary-or wrapping a bitwise-or
// ---------------------------------------------------------------------------
TEST_F(ImplicitContinuousAssignmentTest, ContAssignRhsIsUnaryOr) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::Operation *const rhs = top->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr) << "ContAssign RHS is not an Operation";
  EXPECT_EQ(rhs->getOpType(), vpiUnaryOrOp) << "expected vpiUnaryOrOp (7) -- reduction OR";
}

TEST_F(ImplicitContinuousAssignmentTest, UnaryOrOperandIsBitOr) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::Operation *const outer = top->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getOperands(), nullptr);
  ASSERT_EQ(outer->getOperands()->size(), 1u);

  const hldb::Operation *const inner = any_cast<hldb::Operation>((*outer->getOperands())[0]);
  ASSERT_NE(inner, nullptr) << "unary-or operand is not an Operation";
  EXPECT_EQ(inner->getOpType(), vpiBitOrOp) << "expected vpiBitOrOp (29) -- binary bitwise OR";
}

TEST_F(ImplicitContinuousAssignmentTest, BitOrFirstOperandIsA) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::Operation *const outer = top->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getOperands(), nullptr);
  const hldb::Operation *const inner = any_cast<hldb::Operation>((*outer->getOperands())[0]);
  ASSERT_NE(inner, nullptr);
  ASSERT_NE(inner->getOperands(), nullptr);
  ASSERT_GE(inner->getOperands()->size(), 1u);

  const hldb::RefObj *const a = any_cast<hldb::RefObj>((*inner->getOperands())[0]);
  ASSERT_NE(a, nullptr) << "first bitwise-or operand is not a RefObj";
  EXPECT_EQ(a->getName(), "a");
}

TEST_F(ImplicitContinuousAssignmentTest, BitOrSecondOperandIsB) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::Operation *const outer = top->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(outer, nullptr);
  ASSERT_NE(outer->getOperands(), nullptr);
  const hldb::Operation *const inner = any_cast<hldb::Operation>((*outer->getOperands())[0]);
  ASSERT_NE(inner, nullptr);
  ASSERT_NE(inner->getOperands(), nullptr);
  ASSERT_GE(inner->getOperands()->size(), 2u);

  const hldb::RefObj *const b = any_cast<hldb::RefObj>((*inner->getOperands())[1]);
  ASSERT_NE(b, nullptr) << "second bitwise-or operand is not a RefObj";
  EXPECT_EQ(b->getName(), "b");
}

TEST_F(ImplicitContinuousAssignmentTest, NoProcesses) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

// ---------------------------------------------------------------------------
// The implicit net 'c' in the definition model
// ---------------------------------------------------------------------------
// IEEE 1800-2023 6.10: 'if an identifier appears on the left-hand side of a continuous assignment
// statement' and is undeclared, 'an implicit scalar net of default net type shall be assumed'.
// The definition model records only what the source declares, so it holds no net object for 'c'.
TEST_F(ImplicitContinuousAssignmentTest, DefinitionModelHasNoNetForImplicitC) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  EXPECT_EQ(hldb::findByName<hldb::Net>("c", top->getNets()), nullptr)
      << "the definition model creates no net object for the implicit net 'c'";
}

// With no net object for the implicit net 'c', the LHS reference to it stays unbound.
TEST_F(ImplicitContinuousAssignmentTest, ContAssignLhsCIsUnbound) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::RefObj *const lhs = top->getContAssigns()->at(0)->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), nullptr)
      << "the definition model holds no object for the implicit net 'c' to bind to";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
