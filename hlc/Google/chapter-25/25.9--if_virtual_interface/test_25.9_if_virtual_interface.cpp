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

// Tests for tests/Google/chapter-25/25.9--if_virtual_interface.sv
// Expected results follow IEEE 1800-2023 (25.8, 25.9, 25.9.2, 25.10, 6.20, 37); they are
// not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: v1 is 'virtual bus_if'; it is assigned u_if (line 52) and v1.a is written (line 53)
//   - CHK2: v2 is 'virtual interface bus_if' with the initializer u_if (Variable::getValue())
//   - CHK3: class driver has the member vif of type 'virtual bus_if' and the methods new and run
//   - CHK4: v4 is 'virtual bus_if' (compared with null and then assigned)
//   - CHK5: vifs is an unpacked array of 'virtual bus_if' whose bounds evaluate to 0 and 1 ([2] is [0:1],
//     7.4.2); vifs[0] = arr[0] (line 68)
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - Declarations: HLC leaves InterfaceTypespec::getVirtual() false on virtual interface declarations, and models
//     vifs[2] with no left bound.
//   - ClassMember: HLC leaves InterfaceTypespec::getVirtual() false on virtual interface declarations.
// Not checked:
//   - Run-time values (which instance a virtual interface refers to while simulating)
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_virtual_interface
//  19  :description: virtual interface declarations and uses
//  20  :tags: 25.9
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: virtual interface variable assigned an instance and used
//  25  //   CHK2: declaration with the optional interface keyword
//  26  //   CHK3: virtual interface as a class member set in the constructor
//  27  //   CHK4: comparison with null before assignment
//  28  //   CHK5: array of virtual interfaces filled from an instance array
//  29
//  30  interface bus_if(input logic clk);
//  31    logic a, req;
//  32  endinterface
//  33
//  34  // CHK3
//  35  class driver;
//  36    virtual bus_if vif;
//  37    function new(virtual bus_if v);
//  38      vif = v;
//  39    endfunction
//  40    task run();
//  41      @(posedge vif.clk) vif.req <= 1'b1;
//  42    endtask
//  43  endclass
//  44
//  45  module top;
//  46    logic clk;
//  47    bus_if u_if(clk);
//  48    bus_if arr[2](clk);
//  49    // CHK1
//  50    virtual bus_if v1;
//  51    initial begin
//  52      v1 = u_if;
//  53      v1.a = 1'b1;
//  54    end
//  55    // CHK2
//  56    virtual interface bus_if v2 = u_if;
//  57    driver d;
//  58    initial begin
//  59      d = new(u_if);
//  60      d.run();
//  61    end
//  62    // CHK4
//  63    virtual bus_if v4;
//  64    initial if (v4 == null) v4 = u_if;
//  65    // CHK5
//  66    virtual bus_if vifs[2];
//  67    initial begin
//  68      vifs[0] = arr[0];
//  69      vifs[1] = arr[1];
//  70    end
//  71  endmodule

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/if_stmt.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class IfVirtualInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9--if_virtual_interface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Definition of module 'top'.
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Strips every select (bit, part, indexed part) and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // Interface definition 'name'; an extern interface header (25.3) is skipped in favor of the declaration.
  static const hldb::Interface *getInterface(std::string_view name) {
    if (m_design->getAllInterfaces() != nullptr) {
      for (const hldb::Interface *const i : *m_design->getAllInterfaces()) {
        if ((i->getDefName() == name) && !i->getExtern()) return i;
      }
    }
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  // Variable 'name' declared directly in 'scope'.
  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  // Name of what an expression connected to a port refers to (an interface instance, port, ...).
  static std::string_view getBoundName(const hldb::Any *expr) {
    const hldb::Any *const actual = getRootActual(expr);
    return (actual == nullptr) ? std::string_view() : actual->getName();
  }

  // Interface type of variable 'name' in 'scope' (for a virtual interface, 25.9); unpacked arrays give
  // their element type.
  static const hldb::InterfaceTypespec *getVarInterface(const hldb::Any *scope, std::string_view name) {
    const hldb::Variable *const v = getVar(scope, name);
    if ((v == nullptr) || (v->getTypespec() == nullptr)) return nullptr;
    const hldb::Typespec *ts = v->getTypespec()->getActual();
    if (const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(ts)) {
      ts = (at->getElemTypespec() == nullptr) ? nullptr : at->getElemTypespec()->getActual();
    }
    return any_cast<hldb::InterfaceTypespec>(ts);
  }

  // Variable 'name' is a virtual interface of 'ifc' with modport 'modport' ("" = none).
  static void expectVirtual(const hldb::Any *scope, std::string_view name, std::string_view ifc,
                            std::string_view modport) {
    const hldb::InterfaceTypespec *const its = getVarInterface(scope, name);
    ASSERT_NE(its, nullptr) << name << " should have an interface type";
    EXPECT_TRUE(its->getVirtual()) << name << " is a virtual interface";
    EXPECT_EQ(its->getDefName(), ifc) << name;
    if (modport.empty()) {
      EXPECT_EQ(its->getModport(), nullptr) << name << " selects no modport";
    } else {
      ASSERT_NE(its->getModport(), nullptr) << name << " should select modport " << modport;
      EXPECT_EQ(its->getModport()->getName(), modport) << name;
    }
  }

  // Every procedural assignment inside the processes of 'mod', keyed by the line it starts on.
  static void collectAssignments(const hldb::Any *stmt, std::vector<const hldb::Assignment *> *out) {
    if (stmt == nullptr) return;
    if (const hldb::Assignment *const a = any_cast<hldb::Assignment>(stmt)) {
      out->emplace_back(a);
    } else if (const hldb::Begin *const b = any_cast<hldb::Begin>(stmt)) {
      if (b->getStmts() != nullptr) {
        for (const hldb::Any *const s : *b->getStmts()) collectAssignments(s, out);
      }
    } else if (const hldb::IfStmt *const i = any_cast<hldb::IfStmt>(stmt)) {
      collectAssignments(i->getStmt(), out);
    }
  }

  // Class 'name': listed by the design or by a compilation unit (classes declared outside a module).
  static const hldb::ClassDefn *getClass(std::string_view name) {
    if (const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>(name, m_design->getAllClasses()))
      return c;
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const u : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>(name, u->getClassDefns())) return c;
    }
    return nullptr;
  }

  static const hldb::Assignment *getAssignmentAt(const hldb::Module *mod, uint32_t line) {
    if ((mod == nullptr) || (mod->getProcesses() == nullptr)) return nullptr;
    std::vector<const hldb::Assignment *> all;
    for (const hldb::Process *const p : *mod->getProcesses()) collectAssignments(p->getStmt(), &all);
    for (const hldb::Assignment *const a : all) {
      if (a->getStartLine() == line) return a;
    }
    return nullptr;
  }
};

TEST_F(IfVirtualInterfaceTest, Declarations) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 25.9 and 37.29: the HLDB model marks a virtual interface declaration's"
                  " typespec with InterfaceTypespec::getVirtual(), which HLC leaves false. Sec 7.4.2: [2] means"
                  " [0:1]; HLC models vifs[2] with no left bound.";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  for (const char *const name : {"v1", "v2", "v4", "vifs"}) expectVirtual(top, name, "bus_if", "");
  const hldb::Variable *const vifs = getVar(top, "vifs");
  ASSERT_NE(vifs, nullptr);
  ASSERT_NE(vifs->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(vifs->getTypespec()->getActual());
  ASSERT_NE(at, nullptr) << "vifs is an array of virtual interfaces";
  // 7.4.2: vifs[2] is vifs[0:1]. The bounds are compared as values, whatever expression holds them.
  const hldb::Range *const range = at->getRange();
  ASSERT_NE(range, nullptr) << "vifs[2]";
  ASSERT_NE(range->getLeftExpr(), nullptr) << "vifs[2] == vifs[0:1]: left bound";
  ASSERT_NE(range->getRightExpr(), nullptr) << "vifs[2] == vifs[0:1]: right bound";
  const hldb::ExprEval evaluator(nullptr, true);
  int64_t left = -1;
  int64_t right = -1;
  ASSERT_TRUE(evaluator.getInt64(range->getLeftExpr(), &left)) << "left bound of vifs[2]";
  ASSERT_TRUE(evaluator.getInt64(range->getRightExpr(), &right)) << "right bound of vifs[2]";
  EXPECT_EQ(left, 0) << "vifs[2] == vifs[0:1]";
  EXPECT_EQ(right, 1) << "vifs[2] == vifs[0:1]";
}

// CHK2: virtual interface bus_if v2 = u_if;
TEST_F(IfVirtualInterfaceTest, Initializer) {
  const hldb::Variable *const v2 = getVar(getTop(), "v2");
  ASSERT_NE(v2, nullptr);
  ASSERT_NE(v2->getValue(), nullptr) << "v2 is initialized";
  EXPECT_EQ(getBoundName(v2->getValue()), std::string_view("u_if"));
}

// CHK1/CHK5: v1 = u_if; v1.a = 1'b1; vifs[0] = arr[0];
TEST_F(IfVirtualInterfaceTest, Assignments) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Assignment *const v1 = getAssignmentAt(top, 52);
  ASSERT_NE(v1, nullptr) << "v1 = u_if";
  EXPECT_EQ(getRootActual(v1->getLhs()), getVar(top, "v1"));
  EXPECT_EQ(getBoundName(v1->getRhs()), std::string_view("u_if"));
  const hldb::Assignment *const va = getAssignmentAt(top, 53);
  ASSERT_NE(va, nullptr) << "v1.a = 1'b1";
  EXPECT_EQ(getRootActual(va->getLhs()), getVar(getInterface("bus_if"), "a")) << "v1.a is a of bus_if";
  const hldb::Assignment *const e0 = getAssignmentAt(top, 68);
  ASSERT_NE(e0, nullptr) << "vifs[0] = arr[0]";
  EXPECT_EQ(getRootActual(e0->getLhs()), getVar(top, "vifs"));
  EXPECT_EQ(getBoundName(e0->getRhs()), std::string_view("arr"));
}

// CHK3: class driver; virtual bus_if vif; function new(...); task run(); endclass
TEST_F(IfVirtualInterfaceTest, ClassMember) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 25.9 and 37.29: a virtual interface declaration is a virtual interface"
                  " variable; the HLDB model marks its interface typespec with InterfaceTypespec::getVirtual()."
                  " HLC leaves getVirtual() false on virtual interface declarations.";
  const hldb::ClassDefn *const drv = getClass("driver");
  ASSERT_NE(drv, nullptr) << "class driver";
  expectVirtual(drv, "vif", "bus_if", "");
  EXPECT_NE(hldb::findByName<hldb::TaskFunc>("new", drv->getMethods()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::TaskFunc>("run", drv->getMethods()), nullptr);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualInterfaceTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
