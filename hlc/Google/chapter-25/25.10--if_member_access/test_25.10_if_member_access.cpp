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

// Tests for tests/Google/chapter-25/25.10--if_member_access.sv
// Expected results follow IEEE 1800-2023 (25.8, 25.9, 25.9.2, 25.10, 6.20, 37); they are
// not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - bus_if declares typedef pair_t, a and b ([3:0]), data ([7:0]), h, and p of type pair_t
//   - CHK1: top's initial writes u_if.a = 4'd3 (line 47) and u_if.b = u_if.a + 1 (line 48) -- the
//     names bind to a and b of bus_if
//   - CHK2: sub writes top.u_if.h through a full hierarchical path (line 39)
//   - CHK3: 'bit0 = u_if.data[0]' is a bit select (index 0) and 'nib = u_if.data[7:4]' a part select
//     of data
//   - CHK4: 'x = u_if.p.hi' binds to the struct member hi
//   - No errors: the whole file is legal
// Not checked:
//   - Nothing intentionally left out
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_member_access
//  19  :description: access to interface members
//  20  :tags: 25.10
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: read and write members through the instance name
//  25  //   CHK2: full hierarchical path from another module top.u_if.a
//  26  //   CHK3: bit select and part select of a member
//  27  //   CHK4: struct field of a member
//  28
//  29  interface bus_if;
//  30    typedef struct packed { logic [3:0] lo, hi; } pair_t;
//  31    logic [3:0] a, b;
//  32    logic [7:0] data;
//  33    logic h;
//  34    pair_t p;
//  35  endinterface
//  36
//  37  // CHK2
//  38  module sub;
//  39    initial top.u_if.h = 1'b1;
//  40  endmodule
//  41
//  42  module top;
//  43    bus_if u_if();
//  44    sub u_sub();
//  45    // CHK1
//  46    initial begin
//  47      u_if.a = 4'd3;
//  48      u_if.b = u_if.a + 1;
//  49    end
//  50    // CHK3
//  51    logic bit0;
//  52    logic [3:0] nib;
//  53    assign bit0 = u_if.data[0];
//  54    assign nib = u_if.data[7:4];
//  55    // CHK4
//  56    logic [3:0] x;
//  57    assign x = u_if.p.hi;
//  58  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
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
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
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

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class IfMemberAccessTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.10--if_member_access.hlc"}); }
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

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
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

  // Left/right bounds of a range as written.
  static void expectRange(const hldb::Range *r, std::string_view left, std::string_view right, std::string_view what) {
    ASSERT_NE(r, nullptr) << what;
    const hldb::Constant *const l = any_cast<hldb::Constant>(r->getLeftExpr());
    const hldb::Constant *const rt = any_cast<hldb::Constant>(r->getRightExpr());
    ASSERT_NE(l, nullptr) << what << ": left bound";
    ASSERT_NE(rt, nullptr) << what << ": right bound";
    EXPECT_EQ(l->getDecompile(), left) << what;
    EXPECT_EQ(rt->getDecompile(), right) << what;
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

  // A select reached directly or through a hierarchical reference (u_if.data[0] is a reference whose
  // actual is the select data[0]).
  template <typename T>
  static const T *getSelect(const hldb::Any *expr) {
    if (const T *const t = any_cast<T>(expr)) return t;
    if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return any_cast<T>(ref->getActual());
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

TEST_F(IfMemberAccessTest, ThroughInstanceName) {
  const hldb::Module *const top = getTop();
  const hldb::Interface *const bus = getInterface("bus_if");
  ASSERT_NE(top, nullptr) << "module top not found";
  ASSERT_NE(bus, nullptr);
  const hldb::Assignment *const a = getAssignmentAt(top, 47);
  const hldb::Assignment *const b = getAssignmentAt(top, 48);
  ASSERT_NE(a, nullptr) << "u_if.a = 4'd3";
  ASSERT_NE(b, nullptr) << "u_if.b = u_if.a + 1";
  EXPECT_EQ(getRootActual(a->getLhs()), getVar(bus, "a"));
  EXPECT_EQ(getRootActual(b->getLhs()), getVar(bus, "b"));
  const hldb::Operation *const add = any_cast<hldb::Operation>(b->getRhs());
  ASSERT_NE(add, nullptr) << "u_if.a + 1";
  EXPECT_EQ(add->getOpType(), vpiAddOp);
  ASSERT_NE(add->getOperands(), nullptr);
  ASSERT_EQ(add->getOperands()->size(), 2u);
  EXPECT_EQ(getRootActual(add->getOperands()->at(0)), getVar(bus, "a"));
}

// CHK2: initial top.u_if.h = 1'b1; in module sub
TEST_F(IfMemberAccessTest, FullHierarchicalPath) {
  const hldb::Assignment *const h = getAssignmentAt(getModule("sub"), 39);
  ASSERT_NE(h, nullptr) << "top.u_if.h = 1'b1";
  EXPECT_EQ(getRootActual(h->getLhs()), getVar(getInterface("bus_if"), "h"));
}

// CHK3/CHK4: selects and a struct field through the instance.
TEST_F(IfMemberAccessTest, SelectsAndStructField) {
  const hldb::Module *const top = getTop();
  const hldb::Interface *const bus = getInterface("bus_if");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(bus, nullptr);
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 3u);
  for (const hldb::ContAssign *const ca : *top->getContAssigns()) {
    if (ca->getStartLine() == 53u) {
      const hldb::BitSelect *const bs = getSelect<hldb::BitSelect>(ca->getRhs());
      ASSERT_NE(bs, nullptr) << "u_if.data[0]";
      const hldb::Constant *const idx = any_cast<hldb::Constant>(bs->getIndex());
      ASSERT_NE(idx, nullptr);
      EXPECT_EQ(idx->getDecompile(), std::string_view("0"));
      EXPECT_EQ(getRootActual(bs), getVar(bus, "data"));
    } else if (ca->getStartLine() == 54u) {
      const hldb::PartSelect *const ps = getSelect<hldb::PartSelect>(ca->getRhs());
      ASSERT_NE(ps, nullptr) << "u_if.data[7:4]";
      expectRange(ps->getRange(), "7", "4", "data[7:4]");
      EXPECT_EQ(getRootActual(ps), getVar(bus, "data"));
    } else {
      const hldb::Any *const hi = getRootActual(ca->getRhs());
      ASSERT_NE(hi, nullptr) << "u_if.p.hi is unresolved";
      EXPECT_EQ(hi->getAnyType(), hldb::AnyType::TypespecMember);
      EXPECT_EQ(hi->getName(), std::string_view("hi"));
    }
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfMemberAccessTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
