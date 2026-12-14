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

// Validates that an escaped identifier can be referenced by its non-escaped
// name.  The SV source declares the variable with a backslash prefix:
//   reg \cpu3 ;
// and then references it without the backslash in a continuous assign:
//   assign reference_test = cpu3;
//
// UHDM structure:
//   Variable "cpu3"           -- escaped decl stored without backslash
//   Net "reference_test"      -- explicit wire declaration
//   ContAssign:
//     LHS: RefObj "reference_test"
//     RHS: RefObj "cpu3"  <- non-escaped reference resolves to the same variable
//
// Key assertion: the RHS of the ContAssign carries name "cpu3", confirming
// that the non-escaped form is treated as identical to the escaped form.

#include <hlc/Common/Session.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_typespec.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/gate.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/package.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef_typespec.h>
#include <hldb/udp.h>
#include <hldb/udp_defn.h>
#include <hldb/variable.h>

namespace hlc {

class NonescapedAccess : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.1--nonescaped-access.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("identifiers", d->getAllModules());
}

static const hldb::ContAssign *getContAssign(const hldb::Design *d) {
  const hldb::Module *const top = getTop(d);
  if (!top || !top->getContAssigns()) return nullptr;
  return (*top->getContAssigns())[0];
}

// ----
// Module and variables
// ----
TEST_F(NonescapedAccess, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'identifiers' not found"; }

TEST_F(NonescapedAccess, OneVariableAndOneNetExist) {
  // `default_nettype none` only suppresses implicit nets; it has no effect on
  // explicit declarations. `reg \cpu3;` is an explicit variable declaration,
  // and `wire reference_test;` is an explicit net declaration.
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getVariables(), nullptr);
  EXPECT_EQ(m->getVariables()->size(), 1u);
  ASSERT_NE(m->getNets(), nullptr);
  EXPECT_EQ(m->getNets()->size(), 1u);
}

TEST_F(NonescapedAccess, VariableCpu3ExistsWithoutBackslash) {
  // \cpu3 is declared with backslash but stored in UHDM as plain "cpu3".
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("cpu3", m->getVariables()), nullptr)
      << "variable 'cpu3' should exist (escaped identifier stored without backslash)";
}

TEST_F(NonescapedAccess, NetReferenceTestExists) {
  // wire reference_test; is an explicit net declaration -- modeled as a Net,
  // not a Variable.
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Net>("reference_test", m->getNets()), nullptr)
      << "net 'reference_test' not found";
}

TEST_F(NonescapedAccess, NetReferenceTestHasWireNetType) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  const hldb::Net *const n = hldb::findByName<hldb::Net>("reference_test", m->getNets());
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getNetType(), vpiWire) << "'wire reference_test' should have net_type vpiWire";
}

TEST_F(NonescapedAccess, Cpu3IsNotDuplicatedAsNet) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  if (m->getNets() != nullptr) {
    EXPECT_EQ(hldb::findByName<hldb::Net>("cpu3", m->getNets()), nullptr)
        << "'cpu3' is a reg (variable), must not also appear as a Net";
  }
}

TEST_F(NonescapedAccess, ReferenceTestIsNotDuplicatedAsVariable) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  if (m->getVariables() != nullptr) {
    EXPECT_EQ(hldb::findByName<hldb::Variable>("reference_test", m->getVariables()), nullptr)
        << "'reference_test' is a wire (net), must not also appear as a Variable";
  }
}

// ----
// Continuous assign: assign reference_test = cpu3
// ----
TEST_F(NonescapedAccess, OneContAssignExists) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getContAssigns(), nullptr);
  EXPECT_EQ(m->getContAssigns()->size(), 1u);
}

TEST_F(NonescapedAccess, ContAssignLhsIsReferenceTest) {
  const hldb::ContAssign *const ca = getContAssign(m_design);
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const lhs = ca->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "ContAssign LHS should be a RefObj";
  EXPECT_EQ(lhs->getName(), "reference_test");
}

TEST_F(NonescapedAccess, ContAssignRhsIsCpu3) {
  // The non-escaped reference 'cpu3' resolves to the escaped-identifier variable
  // '\cpu3'.  The RHS RefObj carries name "cpu3" (no backslash).
  const hldb::ContAssign *const ca = getContAssign(m_design);
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const rhs = ca->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr) << "ContAssign RHS should be a RefObj";
  EXPECT_EQ(rhs->getName(), "cpu3") << "non-escaped 'cpu3' should resolve to the \\cpu3 variable";
}

TEST_F(NonescapedAccess, ContAssignRhsResolvesToCpu3Variable) {
  // Confirm the RHS RefObj's vpiActual points to the cpu3 Variable node.
  const hldb::ContAssign *const ca = getContAssign(m_design);
  ASSERT_NE(ca, nullptr);
  const hldb::RefObj *const rhs = ca->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr);
  const hldb::Variable *const var = any_cast<hldb::Variable>(rhs->getActual());
  ASSERT_NE(var, nullptr) << "RHS vpiActual should resolve to a Variable";
  EXPECT_EQ(var->getName(), "cpu3");
}

// ----
// Design elements declared with an escaped name (module users):
//   primitive \cpu_and ...;  interface \cpu_if ;  checker \cpu_chk (logic a);
//   \cpu_and g1 (o1, a, b);  cpu_and g2 (o2, a, b);
//   \cpu_if i1 ();           cpu_if i2 ();           \cpu_chk c1 (a);
//   \and g3 (o3, a, b);      and g4 (o4, a, b);
//   \cpu_pkg ::nibble_t n1;  cpu_pkg::nibble_t n2;
// and module port_user(\cpu_if .mp p).
// Neither the backslash nor the terminating white space is part of the name
// (IEEE 1800-2023 5.6.1), so each instance names the definition, whichever
// spelling it uses.
// ----
static const hldb::Module *getUsers(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("users", d->getAllModules());
}

TEST_F(NonescapedAccess, EscapedPrimitiveIsNamedWithoutBackslash) {
  EXPECT_NE(hldb::findByName<hldb::UdpDefn>("cpu_and", m_design->getAllUdps()), nullptr)
      << "primitive \\cpu_and is named cpu_and";
}

TEST_F(NonescapedAccess, BothSpellingsInstantiateTheEscapedPrimitive) {
  // 29.8: a UDP instance names the primitive; 5.6.1: \cpu_and and cpu_and are the same name.
  const hldb::Module *const m = getUsers(m_design);
  ASSERT_NE(m, nullptr) << "module 'users' not found";
  const hldb::UdpDefn *const defn = hldb::findByName<hldb::UdpDefn>("cpu_and", m_design->getAllUdps());
  ASSERT_NE(defn, nullptr);
  for (std::string_view name : {"g1", "g2"}) {
    const hldb::Udp *const udp = hldb::findByName<hldb::Udp>(name, m->getPrimitives());
    ASSERT_NE(udp, nullptr) << name << " should be a UDP instance";
    EXPECT_EQ(udp->getDefName(), std::string_view("cpu_and")) << name;
    EXPECT_EQ(udp->getUdpDefn(), defn) << name << " should instantiate primitive cpu_and";
    ASSERT_NE(udp->getPrimTerms(), nullptr) << name;
    EXPECT_EQ(udp->getPrimTerms()->size(), 3u) << name << ": one output and two inputs";
  }
}

TEST_F(NonescapedAccess, BothSpellingsInstantiateTheEscapedInterface) {
  const hldb::Module *const m = getUsers(m_design);
  ASSERT_NE(m, nullptr) << "module 'users' not found";
  const hldb::Interface *const itf = hldb::findByDefName<hldb::Interface>("cpu_if", m_design->getAllInterfaces());
  ASSERT_NE(itf, nullptr) << "interface \\cpu_if is named cpu_if";
  for (std::string_view name : {"i1", "i2"}) {
    const hldb::RefInstance *const inst = hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
    ASSERT_NE(inst, nullptr) << name;
    ASSERT_NE(inst->getTypespec(), nullptr) << name;
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(inst->getTypespec());
    ASSERT_NE(ts, nullptr) << name << " should be an interface instance";
    EXPECT_EQ(ts->getDefName(), std::string_view("cpu_if")) << name;
    EXPECT_EQ(ts->getInterface(), itf) << name;
  }
}

TEST_F(NonescapedAccess, EscapedCheckerInstanceNamesTheChecker) {
  const hldb::Module *const m = getUsers(m_design);
  ASSERT_NE(m, nullptr) << "module 'users' not found";
  const hldb::RefInstance *const inst = hldb::findByName<hldb::RefInstance>("c1", m->getRefInstances());
  ASSERT_NE(inst, nullptr);
  ASSERT_NE(inst->getTypespec(), nullptr);
  const hldb::CheckerTypespec *const ts = hldb::getTypespec<hldb::CheckerTypespec>(inst->getTypespec());
  ASSERT_NE(ts, nullptr) << "c1 should be a checker instance";
  ASSERT_NE(ts->getCheckerDecl(), nullptr);
  EXPECT_EQ(ts->getCheckerDecl()->getDefName(), std::string_view("cpu_chk"));
}

TEST_F(NonescapedAccess, EscapedKeywordNamesAPrimitive) {
  // 5.6.1: an escaped keyword is a user-defined identifier. \and instantiates
  // the primitive declared as \and; a plain and is still the built-in gate
  // (28.4).
  const hldb::Module *const m = getUsers(m_design);
  ASSERT_NE(m, nullptr) << "module 'users' not found";
  const hldb::UdpDefn *const defn = hldb::findByName<hldb::UdpDefn>("and", m_design->getAllUdps());
  ASSERT_NE(defn, nullptr) << "primitive \\and is named and";
  const hldb::Udp *const udp = hldb::findByName<hldb::Udp>("g3", m->getPrimitives());
  ASSERT_NE(udp, nullptr) << "g3 should be a UDP instance";
  EXPECT_EQ(udp->getUdpDefn(), defn);
  const hldb::Gate *const gate = hldb::findByName<hldb::Gate>("g4", m->getPrimitives());
  ASSERT_NE(gate, nullptr) << "g4 should be an and gate";
  EXPECT_EQ(gate->getPrimType(), vpiAndPrim);
}

TEST_F(NonescapedAccess, BothSpellingsOfAnEscapedPackageScopeNameThePackage) {
  const hldb::Module *const m = getUsers(m_design);
  ASSERT_NE(m, nullptr) << "module 'users' not found";
  const hldb::Package *const pkg = hldb::findByDefName<hldb::Package>("cpu_pkg", m_design->getAllPackages());
  ASSERT_NE(pkg, nullptr) << "package \\cpu_pkg is named cpu_pkg";
  for (std::string_view name : {"n1", "n2"}) {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(name, m->getVariables());
    ASSERT_NE(var, nullptr) << name;
    const hldb::TypedefTypespec *const ts = hldb::getTypespec<hldb::TypedefTypespec>(var);
    ASSERT_NE(ts, nullptr) << name << " should have the type cpu_pkg::nibble_t";
    EXPECT_EQ(ts->getName(), std::string_view("nibble_t")) << name;
    EXPECT_EQ(ts->getParent(), pkg) << name;
  }
}

TEST_F(NonescapedAccess, EscapedInterfacePortNamesTheModport) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("port_user", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'port_user' not found";
  const hldb::Interface *const itf = hldb::findByDefName<hldb::Interface>("cpu_if", m_design->getAllInterfaces());
  ASSERT_NE(itf, nullptr);
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("mp", itf->getModports());
  ASSERT_NE(mp, nullptr) << "modport \\mp of cpu_if is named mp";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("p", m->getPorts());
  ASSERT_NE(port, nullptr);
  const hldb::RefObj *const lowConn = port->getLowConn<hldb::RefObj>();
  ASSERT_NE(lowConn, nullptr);
  EXPECT_EQ(lowConn->getActual(), mp) << "port p is the interface port cpu_if.mp";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
