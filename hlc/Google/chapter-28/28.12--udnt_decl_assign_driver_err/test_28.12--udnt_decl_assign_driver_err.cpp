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

// IEEE 1800-2023 Sec 28.12: "Combining signal values for nets with user-defined nettypes shall
// follow the rules in 6.6.7." Sec 6.6.7: "A nettype may be declared without a resolution function,
// in which case it shall be an error for a net of that nettype to have multiple drivers." Sec
// 10.3.1: a net declaration assignment "allows a continuous assignment to be placed on a net in the
// same statement that declares the net", so n has two drivers. Checked: an error on the net or on
// the continuous assignment, and the legal lines as written.
// Source: tests/Google/chapter-28/28.12--udnt_decl_assign_driver_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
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

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

class UdntDeclAssignDriverErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.12--udnt_decl_assign_driver_err.hlc"}); }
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

  // Module 'mod' exists and spans the lines 'first' (module header) to 'last' (endmodule).
  static void expectModuleSpan(std::string_view mod, uint32_t first, uint32_t last) {
    const hldb::Module *const m = getModule(mod);
    ASSERT_NE(m, nullptr) << mod;
    EXPECT_EQ(m->getStartLine(), first) << mod;
    EXPECT_EQ(m->getEndLine(), last) << mod;
  }
};

// The continuous assignments of module top that drive 'lhs', in source order.
static std::vector<const hldb::ContAssign *> driversOf(std::string_view lhs) {
  std::vector<const hldb::ContAssign *> result;
  const hldb::Module *const m = UdntDeclAssignDriverErrTest::getModule("top");
  const hldb::Any *const decl = UdntDeclAssignDriverErrTest::getDecl("top", lhs);
  if ((m == nullptr) || (decl == nullptr) || (m->getContAssigns() == nullptr)) return result;
  for (const hldb::ContAssign *const ca : *m->getContAssigns()) {
    if (UdntDeclAssignDriverErrTest::rootActual(ca->getLhs()) == decl) result.emplace_back(ca);
  }
  return result;
}

// The user-defined nettype of net 'name' of module top, or nullptr.
static const hldb::Typedef *nettypeOf(std::string_view name) {
  return hldb::getNettype(any_cast<hldb::Net>(UdntDeclAssignDriverErrTest::getDecl("top", name)));
}

// The name of the resolution function of nettype 'nt', or "" when it has none.
static std::string_view resolutionName(const hldb::Typedef *nt) {
  if ((nt == nullptr) || (nt->getResolutionFunc() == nullptr)) return "";
  const hldb::Function *const f = nt->getResolutionFunc()->getActual<hldb::Function>();
  return (f == nullptr) ? std::string_view("?") : f->getName();
}

// The net declaration assignment is the first driver of n (Sec 10.3.1), so the continuous assignment
// is reported as the second, with the declaration as the other driver.
TEST_F(UdntDeclAssignDriverErrTest, ContinuousAssignmentIsSecondDriver) {
  const Event *const event = findEvent(EventType::MultipleDriversUnresolvedNettype, "n", 29, 10);
  ASSERT_NE(event, nullptr);
  const EventArg *const other = event->getArgument(1);
  ASSERT_NE(other, nullptr);
  EXPECT_EQ(other->m_line, 28u);
  EXPECT_EQ(other->m_column, 6u);
}

// The legal lines: module top, the real variables, the nettype wR of n without a resolution
// function, the declaration assignment n = r1 (the value of the net) and the continuous assignment
// n = r2.
TEST_F(UdntDeclAssignDriverErrTest, LegalLinesAreModeled) {
  expectModuleSpan("top", 26, 30);
  for (const char *const name : {"r1", "r2"}) {
    const hldb::Variable *const v = any_cast<hldb::Variable>(getDecl("top", name));
    ASSERT_NE(v, nullptr) << name;
    EXPECT_NE(hldb::getTypespec<hldb::RealTypespec>(v), nullptr) << name;
  }
  const hldb::Net *const n = any_cast<hldb::Net>(getDecl("top", "n"));
  ASSERT_NE(n, nullptr);
  EXPECT_TRUE(refersTo(n->getValue(), "top", "r1"));
  const hldb::Typedef *const nt = nettypeOf("n");
  ASSERT_NE(nt, nullptr);
  EXPECT_EQ(nt->getName(), std::string_view("wR"));
  EXPECT_EQ(resolutionName(nt), std::string_view(""));
  bool found = false;
  for (const hldb::ContAssign *const ca : driversOf("n")) {
    if (!ca->getNetDeclAssign() && refersTo(ca->getRhs(), "top", "r2")) found = true;
  }
  EXPECT_TRUE(found);
}

// The error is semantic: the file has no fatal and no syntax error.
TEST_F(UdntDeclAssignDriverErrTest, NoFatalOrSyntaxError) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
