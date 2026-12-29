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

// Tests for 6.10--implicit_port_connection.sv (tags: 6.10)
//   module top:  wire a=1, b=0, d;  test mod(a, b, c);  assign d = c;
//   module test: input a, b; output c;  assign c = a | b;
//
// What to check and why (IEEE 1800-2023 6.10 "Implicit declarations",
// p.108, checked before any test code was written):
//   "If an identifier is used in the terminal list of a primitive
//   instance or in the port connection list of a module ... instance
//   ... and that identifier has not been declared previously ... then
//   an implicit scalar net of default net type shall be assumed." "c"
//   in "test mod(a, b, c);" is never declared anywhere in "top" -- this
//   is exactly the circumstance the spec describes, and it is legal,
//   not an error. This file has no :should_fail_because: tag.
//
//   HLC builds the definition model: it records what the source declares
//   and does not create a net object for an implicitly declared net. So
//   "c" in "top" is a plain RefObj named "c" with a null vpiActual, and
//   top's vpiNet collection holds no Net "c".
//
// What is checked:
//   - design has exactly 2 modules (top, test)
//   - top has explicit nets a, b (each with a net declaration assignment,
//     "1" and "0", 6.7.1/10.3.1) and d only; the definition model holds no
//     Net "c"
//   - top has 1 ContAssign: lhs=d, rhs=c (RefObj "c" is unbound)
//   - top has 1 RefInstance named "mod" with 3 port connections; the
//     "c" connection's RefObj is likewise unbound
//   - RefInstance "mod" typespec is a ModuleTypespec named "test" whose
//     getModule() is the definition of module test
//   - test (the submodule, where c is a real explicit "output c" port)
//     has 3 nets (a, b, c) and 3 ports (a:input, b:input, c:output);
//     ContAssign RHS is vpiBitOrOp(a, b)
//
// What is NOT checked and why:
//   - the implicit net "c" itself (scalar, default net type wire): not
//     created in the definition model
//   - diagnostics for the two references to "c" (20:17, 22:13): 6.10
//     makes them legal, so none should be reported, but a check that a
//     diagnostic is absent proves nothing about the construct. HLC
//     currently warns that it cannot resolve "c" at both places.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ImplicitPortConnectionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.10--implicit_port_connection.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ---------------------------------------------------------------------------
// Design level
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortConnectionTest, TwoModulesExist) {
  ASSERT_NE(m_design->getAllModules(), nullptr);
  EXPECT_EQ(m_design->getAllModules()->size(), 2u) << "expected top and test";
}

// ---------------------------------------------------------------------------
// top -- net declarations (a, b, d explicit; c implicit)
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortConnectionTest, TopModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

TEST_F(ImplicitPortConnectionTest, TopHasThreeNets) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  EXPECT_EQ(top->getNets()->size(), 3u) << "expected nets a, b, d -- 'c' is implicit and absent from vpiNet";
}

// IEEE 1800-2023 6.7.1, 10.3.1: "wire a = 1" is a net declaration assignment.
TEST_F(ImplicitPortConnectionTest, TopANetHasDeclarationAssignmentOne) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", top->getNets());
  ASSERT_NE(a, nullptr) << "net 'a' not found in top";
  EXPECT_TRUE(a->getNetDeclAssign()) << "net 'a' has a net declaration assignment";
  const hldb::Constant *const value = a->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "net 'a' has no declaration assignment value";
  EXPECT_EQ(value->getDecompile(), std::string_view("1"));
}

// IEEE 1800-2023 6.7.1, 10.3.1: "wire b = 0" is a net declaration assignment.
TEST_F(ImplicitPortConnectionTest, TopBNetHasDeclarationAssignmentZero) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(b, nullptr) << "net 'b' not found in top";
  EXPECT_TRUE(b->getNetDeclAssign()) << "net 'b' has a net declaration assignment";
  const hldb::Constant *const value = b->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "net 'b' has no declaration assignment value";
  EXPECT_EQ(value->getDecompile(), std::string_view("0"));
}

TEST_F(ImplicitPortConnectionTest, TopDNetExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(hldb::findByName<hldb::Net>("d", top->getNets()), nullptr) << "net 'd' not found in top";
}

TEST_F(ImplicitPortConnectionTest, CIsNotMaterializedAsNetInTop) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getNets(), nullptr);
  EXPECT_EQ(hldb::findByName<hldb::Net>("c", top->getNets()), nullptr)
      << "IEEE 1800-2023 6.10 makes 'c' (used only in the port connection list of "
         "'test mod(a, b, c)', never declared in top) an implicit scalar net; the definition "
         "model creates no net object for it.";
}

// ---------------------------------------------------------------------------
// top -- assign d = c (RHS 'c' stays an unbound RefObj in the definition model)
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortConnectionTest, TopContAssignLhsIsD) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);

  const hldb::RefObj *const lhs = top->getContAssigns()->at(0)->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), "d");
}

TEST_F(ImplicitPortConnectionTest, TopContAssignRhsCStaysUnresolvedRefObj) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);

  const hldb::RefObj *const rhs = top->getContAssigns()->at(0)->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr) << "ContAssign RHS is not a RefObj";
  EXPECT_EQ(rhs->getName(), "c");
  EXPECT_EQ(rhs->getActual<hldb::Net>(), nullptr)
      << "'c' is an implicit net (IEEE 1800-2023 6.10); the definition model holds no net "
         "object for it, so the reference stays unbound.";
}

// ---------------------------------------------------------------------------
// top -- module instantiation: test mod(a, b, c)
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortConnectionTest, TopHasOneRefInstance) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr) << "top has no ref instances";
  EXPECT_EQ(top->getRefInstances()->size(), 1u);
}

TEST_F(ImplicitPortConnectionTest, TopRefInstanceIsNamedMod) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);

  const hldb::RefInstance *const inst = any_cast<hldb::RefInstance>(top->getRefInstances()->at(0));
  ASSERT_NE(inst, nullptr);
  EXPECT_EQ(inst->getName(), "mod");
}

TEST_F(ImplicitPortConnectionTest, TopRefInstanceHasThreePorts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);

  const hldb::RefInstance *const inst = any_cast<hldb::RefInstance>(top->getRefInstances()->at(0));
  ASSERT_NE(inst, nullptr);
  ASSERT_NE(inst->getArguments(), nullptr);
  EXPECT_EQ(inst->getArguments()->size(), 3u);
}

TEST_F(ImplicitPortConnectionTest, TopPortCConnectionHasNoActual) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);

  const hldb::RefInstance *const inst = any_cast<hldb::RefInstance>(top->getRefInstances()->at(0));
  ASSERT_NE(inst, nullptr);
  ASSERT_NE(inst->getArguments(), nullptr);
  ASSERT_EQ(inst->getArguments()->size(), 3u);

  // Third port connection is 'c' -- the legal 6.10 implicit-net circumstance; stays unresolved
  const hldb::NamedArgument *const arg_c = any_cast<hldb::NamedArgument>(inst->getArguments()->at(2));
  ASSERT_NE(arg_c, nullptr);
  const hldb::RefObj *const hc = arg_c->getHighConn<hldb::RefObj>();
  ASSERT_NE(hc, nullptr) << "arg c highConn is not a RefObj";
  EXPECT_EQ(hc->getName(), "c");
  EXPECT_EQ(hc->getActual<hldb::Net>(), nullptr)
      << "'c' is an implicit net (IEEE 1800-2023 6.10); the definition model holds no net "
         "object for it, so the port connection stays unbound.";
}

TEST_F(ImplicitPortConnectionTest, TopRefInstanceModPointsToWorkAtTest) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);

  const hldb::RefInstance *const inst = any_cast<hldb::RefInstance>(top->getRefInstances()->at(0));
  ASSERT_NE(inst, nullptr);
  ASSERT_NE(inst->getTypespec(), nullptr) << "RefInstance 'mod' has no typespec";

  const hldb::ModuleTypespec *const ts = inst->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(ts, nullptr) << "RefInstance 'mod' typespec is not a ModuleTypespec";

  EXPECT_EQ(ts->getName(), "test") << "RefInstance 'mod' in top should point to test";
}

TEST_F(ImplicitPortConnectionTest, TopRefInstanceModTypespecModuleIsTest) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getRefInstances(), nullptr);

  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);

  const hldb::RefInstance *const inst = any_cast<hldb::RefInstance>(top->getRefInstances()->at(0));
  ASSERT_NE(inst, nullptr);
  ASSERT_NE(inst->getTypespec(), nullptr);

  const hldb::ModuleTypespec *const ts = inst->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(ts, nullptr);

  EXPECT_EQ(ts->getModule(), test) << "expected ModuleTypespec::getModule() to be resolved";
}

// ---------------------------------------------------------------------------
// test -- module definition with ports and assign c = a | b
// ---------------------------------------------------------------------------
TEST_F(ImplicitPortConnectionTest, TestModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("test", m_design->getAllModules()), nullptr);
}

TEST_F(ImplicitPortConnectionTest, TestHasThreeNets) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getNets(), nullptr);
  EXPECT_EQ(test->getNets()->size(), 3u) << "expected nets a, b, c in test";
}

TEST_F(ImplicitPortConnectionTest, TestHasThreePorts) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getPorts(), nullptr);
  EXPECT_EQ(test->getPorts()->size(), 3u);
}

TEST_F(ImplicitPortConnectionTest, TestPortAIsInput) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getPorts(), nullptr);

  const hldb::Port *const pa = hldb::findByName<hldb::Port>("a", test->getPorts());
  ASSERT_NE(pa, nullptr) << "port 'a' not found in test";
  EXPECT_EQ(pa->getDirection(), vpiInput);
}

TEST_F(ImplicitPortConnectionTest, TestPortBIsInput) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getPorts(), nullptr);

  const hldb::Port *const pb = hldb::findByName<hldb::Port>("b", test->getPorts());
  ASSERT_NE(pb, nullptr) << "port 'b' not found in test";
  EXPECT_EQ(pb->getDirection(), vpiInput);
}

TEST_F(ImplicitPortConnectionTest, TestPortCIsOutput) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getPorts(), nullptr);

  const hldb::Port *const pc = hldb::findByName<hldb::Port>("c", test->getPorts());
  ASSERT_NE(pc, nullptr) << "port 'c' not found in test";
  EXPECT_EQ(pc->getDirection(), vpiOutput);
}

TEST_F(ImplicitPortConnectionTest, TestContAssignRhsIsBitOr) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getContAssigns(), nullptr);
  ASSERT_EQ(test->getContAssigns()->size(), 1u);

  const hldb::Operation *const rhs = test->getContAssigns()->at(0)->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr) << "test ContAssign RHS is not an Operation";
  EXPECT_EQ(rhs->getOpType(), vpiBitOrOp) << "expected vpiBitOrOp (29)";
}

TEST_F(ImplicitPortConnectionTest, TestBitOrOperandsAreAAndB) {
  const hldb::Module *const test = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(test, nullptr);
  ASSERT_NE(test->getContAssigns(), nullptr);

  const hldb::Operation *const rhs = test->getContAssigns()->at(0)->getRhs<hldb::Operation>();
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
