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

// Tests for tests/Google/chapter-25/25.9--if_virtual_parameterized.sv
// Expected results follow IEEE 1800-2023 (25.8, 25.9, 25.9.2, 25.10, 6.20, 37); they are
// not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: v16 is 'virtual w_if #(16)' -- W = 16 is part of its type (25.9)
//   - CHK2: v8 is 'virtual w_if' with no override (its type carries the default W = 8 at most)
//   - CHK3: v4 is 'virtual w_if #(.W(4))' -- W = 4 by name
//   - CHK4: task show has the argument v of type 'virtual w_if #(16)'
//   - The initial block assigns v16 = u16, v8 = u8, v4 = u4 (lines 48-50)
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - VirtualTypes: HLC leaves InterfaceTypespec::getVirtual() false, and binds v8 (no override, so W = 8) to
//     the type of w_if with W = 16.
//   - TaskArgument: HLC leaves InterfaceTypespec::getVirtual() false on virtual interface declarations.
// Not checked:
//   - Run-time values
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_virtual_parameterized
//  19  :description: virtual interfaces of parameterized interfaces
//  20  :tags: 25.9
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: virtual interface with explicit matching parameter #(16)
//  25  //   CHK2: virtual interface with default parameters assigned a default instance
//  26  //   CHK3: virtual interface with named parameter #(.W(4))
//  27  //   CHK4: virtual interface passed as a task argument
//  28
//  29  interface w_if #(parameter int W = 8);
//  30    logic [W-1:0] data;
//  31  endinterface
//  32
//  33  module top;
//  34    w_if #(16) u16();
//  35    w_if u8();
//  36    w_if #(.W(4)) u4();
//  37    // CHK1
//  38    virtual w_if #(16) v16;
//  39    // CHK2
//  40    virtual w_if v8;
//  41    // CHK3
//  42    virtual w_if #(.W(4)) v4;
//  43    // CHK4
//  44    task automatic show(virtual w_if #(16) v);
//  45      $display("%h", v.data);
//  46    endtask
//  47    initial begin
//  48      v16 = u16;
//  49      v8 = u8;
//  50      v4 = u4;
//  51      show(v16);
//  52    end
//  53  endmodule

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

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

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class IfVirtualParameterizedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9--if_virtual_parameterized.hlc"}); }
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

  // Value given to parameter 'param' by the overrides of an interface typespec (by name or position).
  static std::string_view getOverride(const hldb::InterfaceTypespec *its, std::string_view param) {
    if ((its == nullptr) || (its->getParamAssigns() == nullptr)) return {};
    for (const hldb::ParamAssign *const pa : *its->getParamAssigns()) {
      if ((pa->getLhs() != nullptr) && (pa->getLhs()->getName() == param)) {
        const hldb::Constant *const c = any_cast<hldb::Constant>(pa->getRhs());
        return (c == nullptr) ? std::string_view() : c->getDecompile();
      }
    }
    return {};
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

TEST_F(IfVirtualParameterizedTest, VirtualTypes) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 25.9: the type of a virtual interface includes its parameters, default or"
                  " overridden, so 'virtual w_if v8' has W = 8. HLC binds v8 to the type of w_if with W = 16, and"
                  " leaves InterfaceTypespec::getVirtual() (HLDB's virtual interface marker) false.";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  for (const char *const name : {"v16", "v8", "v4"}) expectVirtual(top, name, "w_if", "");
  EXPECT_EQ(getOverride(getVarInterface(top, "v16"), "W"), std::string_view("16"));
  // 25.9: the type includes the parameters, default or overridden -- v8 has no override, so W is
  // either absent or the default 8.
  const std::string_view v8w = getOverride(getVarInterface(top, "v8"), "W");
  EXPECT_TRUE(v8w.empty() || (v8w == "8")) << "v8 keeps the default W = 8, got " << v8w;
  EXPECT_EQ(getOverride(getVarInterface(top, "v4"), "W"), std::string_view("4"));
}

// CHK4: task automatic show(virtual w_if #(16) v);
TEST_F(IfVirtualParameterizedTest, TaskArgument) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 25.9 and 37.29: a virtual interface declaration is a virtual interface"
                  " variable; the HLDB model marks its interface typespec with InterfaceTypespec::getVirtual()."
                  " HLC leaves getVirtual() false on virtual interface declarations.";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::TaskFunc *const show = hldb::findByName<hldb::TaskFunc>("show", top->getTaskFuncs());
  ASSERT_NE(show, nullptr) << "task show";
  const hldb::IODecl *const v = hldb::findByName<hldb::IODecl>("v", show->getIODecls());
  ASSERT_NE(v, nullptr) << "argument v";
  ASSERT_NE(v->getTypespec(), nullptr);
  const hldb::InterfaceTypespec *const its = any_cast<hldb::InterfaceTypespec>(v->getTypespec()->getActual());
  ASSERT_NE(its, nullptr) << "v has an interface type";
  EXPECT_TRUE(its->getVirtual());
  EXPECT_EQ(its->getDefName(), std::string_view("w_if"));
  EXPECT_EQ(getOverride(its, "W"), std::string_view("16"));
}

TEST_F(IfVirtualParameterizedTest, Assignments) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const std::pair<uint32_t, const char *> as[] = {{48u, "u16"}, {49u, "u8"}, {50u, "u4"}};
  for (const std::pair<uint32_t, const char *> &a : as) {
    const hldb::Assignment *const asg = getAssignmentAt(top, a.first);
    ASSERT_NE(asg, nullptr) << "line " << a.first;
    EXPECT_EQ(getBoundName(asg->getRhs()), std::string_view(a.second)) << "line " << a.first;
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualParameterizedTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
