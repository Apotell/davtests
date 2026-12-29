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

// Tests for 6.10--implicit_port.sv (tags: 6.10)
//   module top(input [3:0] a, input [3:0] b);
//     wire [3:0] c;
//     assign c = a | b;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.10 "Implicit declarations",
// p.108, and 23.2.2.3):
//   6.10: "If an identifier is used in a port expression declaration,
//   then an implicit net of default net type shall be assumed, with the
//   vector width of the port expression declaration." The port
//   expression declarations of 6.10 are the non-ANSI ones (23.2.2.1);
//   this file uses ANSI ports ("input [3:0] a", "input [3:0] b"), which
//   23.2.2.3 makes nets of the default net type (wire) when no net or
//   variable type is given. "c" is a normal, explicitly declared
//   internal wire. This file has no :should_fail_because: tag -- it is
//   legal per spec.
//
// What is checked:
//   - module top exists, has exactly 3 nets: 'a', 'b' (the nets of the
//     ANSI port declarations) and 'c' (explicit internal wire)
//   - module has exactly 2 ports: 'a' and 'b', both vpiInput direction
//   - 'c' is NOT a port (internal wire only)
//   - port 'a' and 'b' lowConn RefObj each resolve to the corresponding
//     Net
//   - 1 ContAssign: LHS RefObj "c" has vpiActual (formally declared),
//     RHS = vpiBitOrOp(a, b)
//   - none of 'a', 'b', 'c' has a net declaration assignment (6.7.1)
//   - top has no processes
//   - net type of 'a', 'b', 'c' is vpiWire (implicit wire from
//     port/internal declarations)
//   - compiler reports zero errors (this file is fully legal)
//
// What is NOT checked and why:
//   - implicit nets from non-ANSI port expression declarations (6.10):
//     this file has none

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ImplicitPortTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.10--implicit_port.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ImplicitPortTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

// ---------------------------------------------------------------------------
// Nets -- a, b (from ports) and c (internal wire) are all formally declared
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortTest, ThreeNetsExist) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  EXPECT_EQ(top->getNets()->size(), 3u) << "expected nets a, b, and c";
}

TEST_F(ImplicitPortTest, ANetExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("a", top->getNets()), nullptr) << "net 'a' not found";
}

TEST_F(ImplicitPortTest, BNetExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("b", top->getNets()), nullptr) << "net 'b' not found";
}

TEST_F(ImplicitPortTest, CNetExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("c", top->getNets()), nullptr)
      << "net 'c' not found -- it is a formally declared internal wire";
}

TEST_F(ImplicitPortTest, ANetTypeIsWire) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", top->getNets());
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getNetType(), vpiWire) << "expected vpiNetType wire (1) for implicit-wire port 'a'";
}

TEST_F(ImplicitPortTest, BNetTypeIsWire) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->getNetType(), vpiWire) << "expected vpiNetType wire (1) for implicit-wire port 'b'";
}

TEST_F(ImplicitPortTest, CNetTypeIsWire) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const c = hldb::findByName<hldb::Net>("c", top->getNets());
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getNetType(), vpiWire) << "expected vpiNetType wire (1) for 'wire [3:0] c'";
}

TEST_F(ImplicitPortTest, ANetHasNoDeclarationAssignment) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", top->getNets());
  ASSERT_NE(a, nullptr);
  EXPECT_FALSE(a->getNetDeclAssign()) << "port 'a' has no net declaration assignment";
  EXPECT_EQ(a->getValue(), nullptr) << "port 'a' has no net declaration assignment";
}

TEST_F(ImplicitPortTest, BNetHasNoDeclarationAssignment) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(b, nullptr);
  EXPECT_FALSE(b->getNetDeclAssign()) << "port 'b' has no net declaration assignment";
  EXPECT_EQ(b->getValue(), nullptr) << "port 'b' has no net declaration assignment";
}

// ---------------------------------------------------------------------------
// Ports -- only a and b; c is an internal wire, not a port
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortTest, TwoPortsExist) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getPorts(), nullptr);
  EXPECT_EQ(top->getPorts()->size(), 2u) << "only a and b are ports; c is an internal wire";
}

TEST_F(ImplicitPortTest, PortAIsInput) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Port *const pa = hldb::findByName<hldb::Port>("a", top->getPorts());
  ASSERT_NE(pa, nullptr) << "port 'a' not found";
  EXPECT_EQ(pa->getDirection(), vpiInput);
}

TEST_F(ImplicitPortTest, PortBIsInput) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Port *const pb = hldb::findByName<hldb::Port>("b", top->getPorts());
  ASSERT_NE(pb, nullptr) << "port 'b' not found";
  EXPECT_EQ(pb->getDirection(), vpiInput);
}

TEST_F(ImplicitPortTest, CIsNotAPort) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getPorts(), nullptr);
  EXPECT_EQ(hldb::findByName<hldb::Port>("c", top->getPorts()), nullptr)
      << "'c' should not appear in vpiPort -- it is an internal wire only";
}

TEST_F(ImplicitPortTest, PortALowConnResolvesToNetA) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Port *const pa = hldb::findByName<hldb::Port>("a", top->getPorts());
  ASSERT_NE(pa, nullptr);
  const hldb::RefObj *const lc = pa->getLowConn<hldb::RefObj>();
  ASSERT_NE(lc, nullptr) << "port 'a' has no lowConn RefObj";
  const hldb::Net *const net = lc->getActual<hldb::Net>();
  ASSERT_NE(net, nullptr) << "port 'a' lowConn does not resolve to a Net";
  EXPECT_EQ(net->getName(), "a");
}

TEST_F(ImplicitPortTest, PortBLowConnResolvesToNetB) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Port *const pb = hldb::findByName<hldb::Port>("b", top->getPorts());
  ASSERT_NE(pb, nullptr);
  const hldb::RefObj *const lc = pb->getLowConn<hldb::RefObj>();
  ASSERT_NE(lc, nullptr) << "port 'b' has no lowConn RefObj";
  const hldb::Net *const net = lc->getActual<hldb::Net>();
  ASSERT_NE(net, nullptr) << "port 'b' lowConn does not resolve to a Net";
  EXPECT_EQ(net->getName(), "b");
}

// ---------------------------------------------------------------------------
// Continuous assignment -- assign c = a | b
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortTest, ContAssignExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  EXPECT_EQ(top->getContAssigns()->size(), 1u);
}

TEST_F(ImplicitPortTest, ContAssignLhsIsCWithActual) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::RefObj *const lhs = top->getContAssigns()->at(0)->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), "c");
  EXPECT_NE(lhs->getActual(), nullptr) << "'c' is formally declared -- LHS RefObj should have a vpiActual";
}

TEST_F(ImplicitPortTest, ContAssignRhsIsBitOr) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::Operation *const rhs = top->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr) << "ContAssign RHS is not an Operation";
  EXPECT_EQ(rhs->getOpType(), vpiBitOrOp) << "expected vpiBitOrOp (29)";
}

TEST_F(ImplicitPortTest, BitOrOperandsAreAAndB) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::Operation *const rhs = top->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  ASSERT_NE(rhs->getOperands(), nullptr);
  ASSERT_EQ(rhs->getOperands()->size(), 2u);

  const hldb::RefObj *const op0 = any_cast<hldb::RefObj>((*rhs->getOperands())[0]);
  const hldb::RefObj *const op1 = any_cast<hldb::RefObj>((*rhs->getOperands())[1]);
  ASSERT_NE(op0, nullptr) << "first operand is not a RefObj";
  ASSERT_NE(op1, nullptr) << "second operand is not a RefObj";
  EXPECT_EQ(op0->getName(), "a");
  EXPECT_EQ(op1->getName(), "b");
}

TEST_F(ImplicitPortTest, CNetHasNoDeclarationAssignment) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const c = hldb::findByName<hldb::Net>("c", top->getNets());
  ASSERT_NE(c, nullptr);
  EXPECT_FALSE(c->getNetDeclAssign()) << "'wire [3:0] c;' has no net declaration assignment";
  EXPECT_EQ(c->getValue(), nullptr)
      << "internal wire 'c' has no net declaration assignment -- it is driven by the separate assign";
}

TEST_F(ImplicitPortTest, NoProcesses) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

TEST_F(ImplicitPortTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0)
      << "IEEE 1800-2023 6.10: an identifier used only in a port expression declaration ('input "
         "[3:0] a') gets an implicit net of default type -- this is legal, not an error";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
