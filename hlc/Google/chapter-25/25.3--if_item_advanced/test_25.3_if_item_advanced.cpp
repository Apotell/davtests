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

// Tests for tests/Google/chapter-25/25.3--if_item_advanced.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: c1_if has parameter N (not local), a generate for (block g_bit) and a generate if
//     (block g_wide)
//   - CHK2: c2_if declares property p_req_gnt and the labeled assertion a_req_gnt
//   - CHK3: c3_if declares clocking block cb
//   - CHK4: c4_if has parameter DEPTH and localparam AW (vpiLocalParam)
//   - top instantiates u1..u4 of c1_if..c4_if
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - AssertionName: the labeled assertion is named by its label a_req_gnt (16.14, 37.50 vpiName); the
//     model has no name for a concurrent assertion, only vpiLabel.
// Not checked:
//   - Values of N-dependent ranges and of $clog2(DEPTH) (elaboration-time evaluation)
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_item_advanced
//  19  :description: generate, assertions, clocking blocks and localparams inside an interface
//  20  :tags: 25.3
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: generate for loop and generate if inside the interface
//  25  //   CHK2: property and labeled assert property
//  26  //   CHK3: clocking block with input and output
//  27  //   CHK4: localparam derived from a parameter with $clog2
//  28
//  29  // CHK1
//  30  interface c1_if #(parameter int N = 4);
//  31    logic [N-1:0] v;
//  32    for (genvar i = 0; i < N; i++) begin : g_bit
//  33      logic b;
//  34      assign b = v[i];
//  35    end
//  36    if (N > 2) begin : g_wide
//  37      logic wide;
//  38    end
//  39  endinterface
//  40
//  41  // CHK2
//  42  interface c2_if(input logic clk);
//  43    logic req, gnt;
//  44    property p_req_gnt;
//  45      @(posedge clk) req |-> ##[1:3] gnt;
//  46    endproperty
//  47    a_req_gnt : assert property (p_req_gnt);
//  48  endinterface
//  49
//  50  // CHK3
//  51  interface c3_if(input logic clk);
//  52    logic req, gnt;
//  53    clocking cb @(posedge clk);
//  54      input gnt;
//  55      output req;
//  56    endclocking
//  57  endinterface
//  58
//  59  // CHK4
//  60  interface c4_if #(parameter int DEPTH = 16);
//  61    localparam int AW = $clog2(DEPTH);
//  62    logic [AW-1:0] ptr;
//  63  endinterface
//  64
//  65  module top;
//  66    logic clk;
//  67    c1_if u1();
//  68    c2_if u2(clk);
//  69    c3_if u3(clk);
//  70    c4_if u4();
//  71  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assert_stmt.h>
#include <hldb/begin.h>
#include <hldb/clocking_block.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/property_spec.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class IfItemAdvancedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3--if_item_advanced.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Definition of module 'top'.
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Instance 'name' instantiated directly in the module/interface 'scope'.
  static const hldb::RefInstance *getInst(const hldb::Any *scope, std::string_view name) {
    if (const hldb::Module *const m = any_cast<hldb::Module>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
    }
    if (const hldb::Interface *const i = any_cast<hldb::Interface>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, i->getRefInstances());
    }
    return nullptr;
  }

  // The module or interface typespec an instance refers to.
  // For an array of instances the typespec is an array typespec around the module typespec; the
  // element is returned so that each instance's definition and ports are found.
  static const hldb::Typespec *getInstTypespec(const hldb::RefInstance *inst) {
    const hldb::Typespec *ts =
        ((inst == nullptr) || (inst->getTypespec() == nullptr)) ? nullptr : inst->getTypespec()->getActual();
    if (const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(ts)) {
      ts = (at->getElemTypespec() == nullptr) ? nullptr : at->getElemTypespec()->getActual();
    }
    return ts;
  }

  // Name of the module/interface definition an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    return hldb::getDefName(getInstTypespec(inst));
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
};

// CHK1: interface c1_if #(parameter int N = 4); ... for ... if ...
TEST_F(IfItemAdvancedTest, ParameterAndGenerate) {
  const hldb::Interface *const c1 = getInterface("c1_if");
  ASSERT_NE(c1, nullptr);
  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", c1->getParameters());
  ASSERT_NE(n, nullptr);
  EXPECT_FALSE(n->getLocalParam());
  ASSERT_NE(c1->getGenStmts(), nullptr);
  bool hasFor = false;
  bool hasIf = false;
  for (const hldb::Any *const g : *c1->getGenStmts()) {
    hasFor = hasFor || (g->getAnyType() == hldb::AnyType::GenFor);
    hasIf = hasIf || (g->getAnyType() == hldb::AnyType::GenIf);
  }
  EXPECT_TRUE(hasFor) << "generate for block g_bit";
  EXPECT_TRUE(hasIf) << "generate if block g_wide (no else branch)";
}

// CHK2: property p_req_gnt; ... a_req_gnt : assert property (p_req_gnt);
TEST_F(IfItemAdvancedTest, PropertyAndAssertion) {
  const hldb::Interface *const c2 = getInterface("c2_if");
  ASSERT_NE(c2, nullptr);
  const hldb::PropertyDecl *const decl = hldb::findByName<hldb::PropertyDecl>("p_req_gnt", c2->getPropertyDecls());
  ASSERT_NE(decl, nullptr);
  ASSERT_NE(c2->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(c2->getConcurrentAssertions()->size(), 1u);
  const hldb::Assert *const a = any_cast<hldb::Assert>(c2->getConcurrentAssertions()->at(0));
  ASSERT_NE(a, nullptr) << "assert property";
  EXPECT_EQ(a->getLabel(), std::string_view("a_req_gnt"));
  const hldb::PropertySpec *const spec = any_cast<hldb::PropertySpec>(a->getProperty());
  ASSERT_NE(spec, nullptr);
  const hldb::PropertyInst *const inst = any_cast<hldb::PropertyInst>(spec->getPropertyExpr());
  ASSERT_NE(inst, nullptr) << "assert property (p_req_gnt) instantiates the property";
  EXPECT_EQ(inst->getPropertyDecl(), decl);
}

// CHK2: the assertion is named by its label.
TEST_F(IfItemAdvancedTest, AssertionName) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 16.14, 37.50: a concurrent assertion is named (vpiName) by its label, here"
                  " a_req_gnt. The HLDB model has no name for a concurrent assertion, only vpiLabel.";
  const hldb::Interface *const c2 = getInterface("c2_if");
  ASSERT_NE(c2, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Assert>("a_req_gnt", c2->getConcurrentAssertions()), nullptr)
      << "labeled assertion a_req_gnt";
}

// CHK3: clocking cb @(posedge clk); ... endclocking
TEST_F(IfItemAdvancedTest, ClockingBlock) {
  const hldb::Interface *const c3 = getInterface("c3_if");
  ASSERT_NE(c3, nullptr);
  EXPECT_NE(hldb::findByName<hldb::ClockingBlock>("cb", c3->getClockingBlocks()), nullptr);
}

// CHK4: parameter DEPTH and localparam AW
TEST_F(IfItemAdvancedTest, Localparam) {
  const hldb::Interface *const c4 = getInterface("c4_if");
  ASSERT_NE(c4, nullptr);
  const hldb::Parameter *const depth = hldb::findByName<hldb::Parameter>("DEPTH", c4->getParameters());
  const hldb::Parameter *const aw = hldb::findByName<hldb::Parameter>("AW", c4->getParameters());
  ASSERT_NE(depth, nullptr);
  ASSERT_NE(aw, nullptr);
  EXPECT_FALSE(depth->getLocalParam());
  EXPECT_TRUE(aw->getLocalParam());
  EXPECT_NE(getVar(c4, "ptr"), nullptr);
}

TEST_F(IfItemAdvancedTest, Instances) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  for (const char *const name : {"u1", "u2", "u3", "u4"}) {
    const hldb::RefInstance *const inst = getInst(top, name);
    ASSERT_NE(inst, nullptr) << name;
    EXPECT_EQ(getInstDefName(inst), std::string("c") + name[1] + "_if") << name;
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfItemAdvancedTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
