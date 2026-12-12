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

// IEEE 1800-2023 Sec 28.12: "Nets with user-defined nettypes shall not have strength levels." "Any
// strength associated with any drivers of a net with a user-defined nettype shall be ignored." The
// data type and resolution function are the Sec 6.6.7 example: "typedef struct { real field1; bit
// field2; } T;" with "function automatic T Tsum (input T driver[]);". Checked: the nettype wTsum of
// the nets s and s2 and its resolution function Tsum, the two strength drivers of s, and the net
// declaration assignment of s2.
// Source: tests/Google/chapter-28/28.12--udnt_struct_drivers.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/any.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/bit_typespec.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/delay_term.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/gate.h>
#include <hldb/gate_array.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/primitive_array.h>
#include <hldb/range.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/switch_array.h>
#include <hldb/switch_tran.h>
#include <hldb/typedef.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/typespec_member.h>
#include <string_view>
#include <vector>

namespace hlc {

class UdntStructDriversTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.12--udnt_struct_drivers.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Net, variable or port 'name' declared in module 'mod'.
  static const hldb::Any *getDecl(std::string_view mod, std::string_view name) {
    const hldb::Module *const m = getModule(mod);
    if (m == nullptr) return nullptr;
    if (const hldb::Net *const n = hldb::findByName<hldb::Net>(name, m->getNets())) return n;
    if (const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, m->getVariables())) return v;
    return hldb::findByName<hldb::Port>(name, m->getPorts());
  }

  // Strips every select and returns what the innermost reference is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return nullptr;
    }
    return nullptr;
  }

  // 'expr' refers (through any selects) to the declaration 'name' of module 'mod', which must exist.
  static ::testing::AssertionResult refersTo(const hldb::Any *expr, std::string_view mod, std::string_view name) {
    const hldb::Any *const decl = getDecl(mod, name);
    if (decl == nullptr) return ::testing::AssertionFailure() << "no declaration '" << name << "' in " << mod;
    if (rootActual(expr) != decl) return ::testing::AssertionFailure() << "does not refer to '" << name << "'";
    return ::testing::AssertionSuccess();
  }

  static void expectClean() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
    EXPECT_EQ(stats.m_errors, 0);
  }
};

// The continuous assignments of module top that drive 'lhs', in source order.
static std::vector<const hldb::ContAssign *> driversOf(std::string_view lhs) {
  std::vector<const hldb::ContAssign *> result;
  const hldb::Module *const m = UdntStructDriversTest::getModule("top");
  const hldb::Any *const decl = UdntStructDriversTest::getDecl("top", lhs);
  if ((m == nullptr) || (decl == nullptr) || (m->getContAssigns() == nullptr)) return result;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (UdntStructDriversTest::rootActual(ca->getLhs()) == decl) result.emplace_back(ca);
  }
  return result;
}

// The user-defined nettype of net 'name' of module top, or nullptr.
static const hldb::Typedef *nettypeOf(std::string_view name) {
  return hldb::getNettype(any_cast<hldb::Net>(UdntStructDriversTest::getDecl("top", name)));
}

// The name of the resolution function of nettype 'nt', or "" when it has none.
static std::string_view resolutionName(const hldb::Typedef *nt) {
  if ((nt == nullptr) || (nt->getResolutionFunc() == nullptr)) return "";
  const hldb::Function *const f = nt->getResolutionFunc()->getActual<hldb::Function>();
  return (f == nullptr) ? std::string_view("?") : f->getName();
}

// CHK1/CHK2: s and s2 have the nettype wTsum, resolved by Tsum.
TEST_F(UdntStructDriversTest, Nettype) {
  for (const char *const name : {"s", "s2"}) {
    const hldb::Typedef *const nt = nettypeOf(name);
    ASSERT_NE(nt, nullptr) << name;
    EXPECT_EQ(nt->getName(), std::string_view("wTsum")) << name;
    EXPECT_TRUE(nt->getIsNettype()) << name;
    EXPECT_EQ(resolutionName(nt), std::string_view("Tsum")) << name;
  }
}

// CHK1: the two drivers of s, with their strengths as written.
TEST_F(UdntStructDriversTest, StrengthDrivers) {
  const std::vector<const hldb::ContAssign *> d = driversOf("s");
  ASSERT_EQ(d.size(), 2u);
  EXPECT_FALSE(d[0]->getNetDeclAssign());
  EXPECT_EQ(d[0]->getStrength0(), vpiSupplyDrive);
  EXPECT_EQ(d[0]->getStrength1(), vpiSupplyDrive);
  EXPECT_TRUE(refersTo(d[0]->getRhs(), "top", "t1"));
  EXPECT_FALSE(d[1]->getNetDeclAssign());
  EXPECT_EQ(d[1]->getStrength0(), vpiHiZ);
  EXPECT_EQ(d[1]->getStrength1(), vpiWeakDrive);
  EXPECT_TRUE(refersTo(d[1]->getRhs(), "top", "t2"));
}

// CHK2: s2 is driven by t1 from its declaration (the value of the net).
TEST_F(UdntStructDriversTest, NetDeclAssignment) {
  const hldb::Net *const s2 = any_cast<hldb::Net>(getDecl("top", "s2"));
  ASSERT_NE(s2, nullptr);
  EXPECT_TRUE(refersTo(s2->getValue(), "top", "t1"));
}

// The unpacked struct T of the nettype: field1 real, field2 bit.
TEST_F(UdntStructDriversTest, StructMembers) {
  const hldb::StructTypespec *const st =
      hldb::getTypedefTarget<hldb::StructTypespec>(any_cast<hldb::Variable>(getDecl("top", "t1")));
  ASSERT_NE(st, nullptr);
  ASSERT_NE(st->getStruct(), nullptr);
  EXPECT_FALSE(st->getStruct()->getPacked());
  ASSERT_NE(st->getStruct()->getMembers(), nullptr);
  ASSERT_EQ(st->getStruct()->getMembers()->size(), 2u);
  const hldb::TypespecMember *const f1 = st->getStruct()->getMembers()->at(0);
  const hldb::TypespecMember *const f2 = st->getStruct()->getMembers()->at(1);
  EXPECT_EQ(f1->getName(), std::string_view("field1"));
  ASSERT_NE(f1->getTypespec(), nullptr);
  ASSERT_NE(f1->getTypespec()->getActual(), nullptr);
  EXPECT_EQ(f1->getTypespec()->getActual()->getAnyType(), hldb::AnyType::RealTypespec);
  EXPECT_EQ(f2->getName(), std::string_view("field2"));
  ASSERT_NE(f2->getTypespec(), nullptr);
  ASSERT_NE(f2->getTypespec()->getActual(), nullptr);
  EXPECT_EQ(f2->getTypespec()->getActual()->getAnyType(), hldb::AnyType::BitTypespec);
}

// The variables t1 and t2 of type T, and the resolution function Tsum: automatic, one input argument
// driver, an assignment and a foreach loop.
TEST_F(UdntStructDriversTest, VariablesAndResolutionFunction) {
  for (const char *const name : {"t1", "t2"}) {
    const hldb::Variable *const v = any_cast<hldb::Variable>(getDecl("top", name));
    ASSERT_NE(v, nullptr) << name;
    EXPECT_NE(hldb::getTypedefTarget<hldb::StructTypespec>(v), nullptr) << name;
  }
  const hldb::Typedef *const nt = nettypeOf("s");
  ASSERT_NE(nt, nullptr);
  ASSERT_NE(nt->getResolutionFunc(), nullptr);
  const hldb::Function *const f = nt->getResolutionFunc()->getActual<hldb::Function>();
  ASSERT_NE(f, nullptr);
  EXPECT_TRUE(f->getAutomatic());
  EXPECT_NE(hldb::getTypedefTarget<hldb::StructTypespec>(f->getReturn()), nullptr);
  ASSERT_NE(f->getIODecls(), nullptr);
  ASSERT_EQ(f->getIODecls()->size(), 1u);
  EXPECT_EQ(f->getIODecls()->front()->getName(), std::string_view("driver"));
  const hldb::Begin *const body = f->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);
  EXPECT_EQ(body->getStmts()->at(0)->getAnyType(), hldb::AnyType::Assignment);
  EXPECT_EQ(body->getStmts()->at(1)->getAnyType(), hldb::AnyType::ForeachStmt);
}

// The whole file is legal, so compilation reports no fatal, syntax or error event.
TEST_F(UdntStructDriversTest, CompilesWithoutErrors) { expectClean(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
