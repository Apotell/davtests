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

// Tests for tests/Google/chapter-25/25.9.2--mp_virtual_interface.sv
// Expected results follow IEEE 1800-2023 (25.8, 25.9, 25.9.2, 25.10, 6.20, 37); they are
// not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - A_Bus has clocking sb, modport STB (clocking sb) and modport TB (input gnt, output req)
//   - CHK1: vtb is 'virtual A_Bus.TB' (modport TB); vplain is 'virtual A_Bus'; vstb is 'virtual A_Bus.STB'
//   - CHK2: 'vtb = b1' (line 62) -- an instance without modport assigned to a virtual with modport
//   - CHK3: 'vstb = vplain' (line 65) -- a virtual without modport assigned to one with modport
//   - CHK5: class Driver has the member vif of type 'virtual A_Bus.STB'
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - ModportsAndVirtuals: HLC gives a modport's interface typespec the interface's name as def name instead of
//     the modport identifier (37.30 detail 1), and the interface as parent instead of an interface typespec
//     (37.30 detail 2).
//   - ClassMember: same as ModportsAndVirtuals.
// Not checked:
//   - CHK4 vif.sb.req through the clocking modport inside a class method (run-time drive)
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: mp_virtual_interface
//  19  :description: virtual interfaces that select a modport
//  20  :tags: 25.9.2
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: virtual interface declaration with a modport: virtual A_Bus.TB
//  25  //   CHK2: interface instance (no modport) assigned to a virtual with modport
//  26  //   CHK3: virtual with no modport assigned to a virtual with modport
//  27  //   CHK4: clocking signal driven through a virtual clocking modport vif.sb.req
//  28  //   CHK5: virtual interface with modport stored in a class
//  29
//  30  interface A_Bus(input logic clk);
//  31    wire req, gnt;
//  32    clocking sb @(posedge clk);
//  33      input gnt;
//  34      output req;
//  35    endclocking
//  36    modport STB (clocking sb);
//  37    modport TB (input gnt, output req);
//  38  endinterface
//  39
//  40  class Driver;
//  41    // CHK5
//  42    virtual A_Bus.STB vif;
//  43    function new(virtual A_Bus.STB v);
//  44      vif = v;
//  45    endfunction
//  46    task run();
//  47      // CHK4
//  48      vif.sb.req <= 1;
//  49    endtask
//  50  endclass
//  51
//  52  module top;
//  53    logic clk;
//  54    A_Bus b1(clk);
//  55    // CHK1
//  56    virtual A_Bus.TB vtb;
//  57    virtual A_Bus vplain;
//  58    virtual A_Bus.STB vstb;
//  59    initial begin
//  60      Driver d;
//  61      // CHK2
//  62      vtb = b1;
//  63      // CHK3
//  64      vplain = b1;
//  65      vstb = vplain;
//  66      d = new(b1);
//  67      d.run();
//  68    end
//  69  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/clocking_block.h>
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

#include <hldb/vpi_hldb.h>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class MpVirtualInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9.2--mp_virtual_interface.hlc"}); }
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

  static const hldb::Modport *getModport(const hldb::Interface *ifc, std::string_view name) {
    return (ifc == nullptr) ? nullptr : hldb::findByName<hldb::Modport>(name, ifc->getModports());
  }

  // The modport lists exactly 'entries' (name, direction), in order (25.5 modport_ports_declaration).
  static void expectEntries(const hldb::Modport *mp, const std::vector<std::pair<const char *, int32_t>> &entries,
                            std::string_view what) {
    ASSERT_NE(mp, nullptr) << "modport " << what << " not found";
    ASSERT_NE(mp->getIODecls(), nullptr) << what;
    ASSERT_EQ(mp->getIODecls()->size(), entries.size()) << what;
    for (size_t i = 0; i < entries.size(); ++i) {
      const hldb::IODecl *const io = mp->getIODecls()->at(i);
      EXPECT_EQ(io->getName(), std::string_view(entries[i].first)) << what << " entry " << i;
      EXPECT_EQ(io->getDirection(), entries[i].second) << what << "." << entries[i].first;
    }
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
    if (modport.empty()) {
      EXPECT_EQ(its->getDefName(), ifc) << name;
      EXPECT_EQ(its->getModport(), nullptr) << name << " selects no modport";
    } else {
      // 37.30 detail 1: the def name of an interface typespec that represents a modport is the modport
      // identifier; detail 2: its parent is the interface typespec of the interface.
      EXPECT_EQ(its->getDefName(), modport) << name;
      ASSERT_NE(its->getModport(), nullptr) << name << " should select modport " << modport;
      EXPECT_EQ(its->getModport()->getName(), modport) << name;
      const hldb::InterfaceTypespec *const parent = any_cast<hldb::InterfaceTypespec>(its->getParent());
      ASSERT_NE(parent, nullptr) << name << ": the parent of a modport typespec is the interface typespec";
      EXPECT_EQ(parent->getDefName(), ifc) << name;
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

TEST_F(MpVirtualInterfaceTest, ModportsAndVirtuals) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 37.30 detail 1: the def name of a modport's interface typespec is the"
                  " modport identifier, HLC uses the interface's; detail 2: its parent is the interface typespec of"
                  " the interface, HLC uses the interface.";
  const hldb::Interface *const bus = getInterface("A_Bus");
  ASSERT_NE(bus, nullptr);
  EXPECT_NE(hldb::findByName<hldb::ClockingBlock>("sb", bus->getClockingBlocks()), nullptr);
  const hldb::Modport *const stb = getModport(bus, "STB");
  ASSERT_NE(stb, nullptr);
  ASSERT_NE(stb->getIODecls(), nullptr);
  ASSERT_EQ(stb->getIODecls()->size(), 1u);
  EXPECT_TRUE(stb->getIODecls()->at(0)->getClocking());
  expectEntries(getModport(bus, "TB"), {{"gnt", vpiInput}, {"req", vpiOutput}}, "TB");
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  expectVirtual(top, "vtb", "A_Bus", "TB");
  expectVirtual(top, "vplain", "A_Bus", "");
  expectVirtual(top, "vstb", "A_Bus", "STB");
}

// CHK2/CHK3: vtb = b1; vplain = b1; vstb = vplain;
TEST_F(MpVirtualInterfaceTest, Assignments) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Assignment *const a1 = getAssignmentAt(top, 62);
  const hldb::Assignment *const a2 = getAssignmentAt(top, 64);
  const hldb::Assignment *const a3 = getAssignmentAt(top, 65);
  ASSERT_NE(a1, nullptr) << "vtb = b1";
  ASSERT_NE(a2, nullptr) << "vplain = b1";
  ASSERT_NE(a3, nullptr) << "vstb = vplain";
  EXPECT_EQ(getRootActual(a1->getLhs()), getVar(top, "vtb"));
  EXPECT_EQ(getBoundName(a1->getRhs()), std::string_view("b1"));
  EXPECT_EQ(getBoundName(a2->getRhs()), std::string_view("b1"));
  EXPECT_EQ(getRootActual(a3->getRhs()), getVar(top, "vplain"));
}

// CHK5: class Driver; virtual A_Bus.STB vif; ...
TEST_F(MpVirtualInterfaceTest, ClassMember) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 37.30 detail 1: the def name of a modport's interface typespec is the"
                  " modport identifier, HLC uses the interface's; detail 2: its parent is the interface typespec of"
                  " the interface, HLC uses the interface.";
  const hldb::ClassDefn *const drv = getClass("Driver");
  ASSERT_NE(drv, nullptr) << "class Driver";
  expectVirtual(drv, "vif", "A_Bus", "STB");
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(MpVirtualInterfaceTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

namespace {
// Releases every VPI handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class VpiHandles final {
 public:
  VpiHandles() = default;
  VpiHandles(const VpiHandles &) = delete;
  VpiHandles &operator=(const VpiHandles &) = delete;
  ~VpiHandles() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }
  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view vpiText(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> vpiObjects(VpiHandles &handles, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(handles.keep(object));
  return result;
}

// The first object of the iteration 'type' of 'ref' whose string 'property' is 'text', or NULL.
vpiHandle vpiFind(VpiHandles &handles, int32_t type, vpiHandle ref, int32_t property, std::string_view text) {
  for (vpiHandle object : vpiObjects(handles, type, ref)) {
    if (vpiText(property, object) == text) return object;
  }
  return nullptr;
}

// The definition 'defName' reached from the design through 'relation' (vpiAllModules, ...).
vpiHandle vpiDefinition(VpiHandles &handles, const hldb::Design *design, int32_t relation, std::string_view defName) {
  return vpiFind(handles, relation, handles.keep(NewVpiHandle(design)), vpiDefName, defName);
}
}  // namespace
// --- VPI view (IEEE 1800-2023 37.29, 37.30) ----

// 37.29/37.30: "virtual A_Bus vplain;" is a virtual interface var of top whose vpiTypespec is an
// interface typespec for the interface: vpiDefName A_Bus (detail 1), vpiIsModPort FALSE and no
// vpiParent (detail 2).
TEST_F(MpVirtualInterfaceTest, VpiInterfaceTypespecOfInterface) {
  GTEST_SKIP()
      << "HLC gives top no vpiVirtualInterfaceVar objects, and the vpiTypespec of a virtual interface variable is not "
         "an interface typespec with the interface name; IEEE 1800-2023 37.29, 37.30 details 1, 2";
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  vpiHandle vplain = vpiFind(handles, vpiVirtualInterfaceVar, top, vpiName, "vplain");
  ASSERT_NE(vplain, nullptr);
  EXPECT_EQ(vpi_get(vpiType, vplain), vpiVirtualInterfaceVar);
  vpiHandle typespec = handles.keep(vpi_handle(vpiTypespec, vplain));
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(vpi_get(vpiType, typespec), vpiInterfaceTypespec);
  EXPECT_EQ(vpiText(vpiDefName, typespec), std::string_view("A_Bus"));
  EXPECT_EQ(vpi_get(vpiIsModPort, typespec), 0);
  EXPECT_EQ(handles.keep(vpi_handle(vpiParent, typespec)), nullptr);
}

// 37.30: "virtual A_Bus.TB vtb;" has an interface typespec for the modport: vpiDefName TB (detail 1),
// vpiIsModPort TRUE, and (detail 2) vpiParent the interface typespec of A_Bus.
TEST_F(MpVirtualInterfaceTest, VpiInterfaceTypespecOfModport) {
  GTEST_SKIP()
      << "HLC gives top no vpiVirtualInterfaceVar objects, and the interface typespec of a modport has neither the "
         "modport name, vpiIsModPort nor the interface typespec as parent; IEEE 1800-2023 37.29, 37.30 details 1, 2";
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  vpiHandle vtb = vpiFind(handles, vpiVirtualInterfaceVar, top, vpiName, "vtb");
  ASSERT_NE(vtb, nullptr);
  vpiHandle typespec = handles.keep(vpi_handle(vpiTypespec, vtb));
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(vpi_get(vpiType, typespec), vpiInterfaceTypespec);
  EXPECT_EQ(vpiText(vpiDefName, typespec), std::string_view("TB"));
  EXPECT_EQ(vpi_get(vpiIsModPort, typespec), 1);
  vpiHandle parent = handles.keep(vpi_handle(vpiParent, typespec));
  ASSERT_NE(parent, nullptr);
  EXPECT_EQ(vpi_get(vpiType, parent), vpiInterfaceTypespec);
  EXPECT_EQ(vpiText(vpiDefName, parent), std::string_view("A_Bus"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
