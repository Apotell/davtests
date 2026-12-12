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

// Tests for tests/Google/chapter-25/25.9--if_virtual_parameterized_modport.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC log.
//   - 25.9: "virtual [ interface ] interface_identifier [ parameter_value_assignment ] [ . modport_identifier ]"
//     declares a virtual interface. "The type of an interface shall include actual parameters, default or
//     overridden, used in ... the declaration of a virtual interface variable." "A virtual interface
//     declaration may select a modport of an interface in which case the modport is also part of its type."
//   - 25.10: through a modport, only the items the modport lists are accessible.
//   - 37.29: a virtual interface variable has an interface typespec. The HLDB interface typespec also
//     carries vpiVirtual, the interface it names (vpiInterface) and the modport (vpiModport).
//
// Checked:
//   - CHK1: v16 is 'virtual w_if #(16).mp': virtual, W = 16, modport mp
//   - CHK2: v4 is 'virtual w_if #(.W(4)).mp': virtual, W = 4 by name, modport mp
//   - CHK3: v8 is 'virtual w_if.mp': virtual, no override, modport mp
//   - CHK4: in "virtual w_if #(N + 1).mp vn" N is the module's localparam (23.9), and mp is selected
//   - The interface each typespec names has the parameter values of the declaration (W = 16, 4, 8),
//     and the modport is that interface's modport mp
//   - No errors: the whole file is legal
// Not checked:
//   - The typespec's vpiDefName and vpiParent (37.30 details 1-2, for a typespec that represents a
//     modport, as "virtual SBus#(32).phy" in 37.30 detail 3): HLC names it after the interface and
//     parents it elsewhere, a separate known gap
//   - Run-time values
//
// Source under test (line numbers match the .sv file):
//  28  interface w_if #(parameter int W = 8);
//  29    logic [W-1:0] data;
//  30    logic ready;
//  31    modport mp(input data);
//  32  endinterface
//  33
//  34  module top;
//  35    w_if #(16) u16();
//  36    w_if #(.W(4)) u4();
//  37    w_if u8();
//  38    // CHK1
//  39    virtual w_if #(16).mp v16;
//  40    // CHK2
//  41    virtual w_if #(.W(4)).mp v4;
//  42    // CHK3
//  43    virtual w_if.mp v8;
//  44    initial begin
//  45      v16 = u16;
//  46      v4 = u4;
//  47      v8 = u8;
//  48      $display("%h %h %h", v16.data, v4.data, v8.data);
//  49    end
//  50  endmodule
//  51
//  52  // CHK4: a name in the parameter values is the declaring scope's (23.9), here the module's localparam N
//  53  module uses_param;
//  54    localparam int N = 3;
//  55    w_if #(N + 1) u();
//  56    virtual w_if #(N + 1).mp vn;
//  57    initial vn = u;
//  58  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/modport.h>
#include <hldb/operation.h>
#include <hldb/module.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class IfVirtualParameterizedModportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9--if_virtual_parameterized_modport.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Interface typespec of variable 'name' in module top.
  static const hldb::InterfaceTypespec *getVarInterface(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, top->getVariables());
    return (v == nullptr) ? nullptr : hldb::getTypespec<hldb::InterfaceTypespec>(v);
  }

  // Value of parameter 'param' of interface 'ifc' ("" when it has none).
  static std::string_view getParameterValue(const hldb::Interface *ifc, std::string_view param) {
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(param, ifc->getParameters());
    if (p == nullptr) return {};
    const hldb::Constant *const c = any_cast<hldb::Constant>(p->getExpr());
    return (c == nullptr) ? std::string_view() : c->getDecompile();
  }

  // Value given to parameter 'param' by the overrides of an interface typespec ("" when not overridden).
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

  // Variable 'name' is a virtual interface of w_if through modport mp. 'written' is the value written
  // for W ("" = none) and 'width' the value W has in the interface type (25.9: default or overridden).
  static void expectVirtualModport(std::string_view name, std::string_view written, std::string_view width) {
    const hldb::InterfaceTypespec *const its = getVarInterface(name);
    ASSERT_NE(its, nullptr) << name << " should have an interface type";
    EXPECT_TRUE(its->getVirtual()) << name << " is a virtual interface";
    EXPECT_EQ(getOverride(its, "W"), written) << name;

    const hldb::Interface *const ifc = its->getInterface();
    ASSERT_NE(ifc, nullptr) << name << " names an interface";
    EXPECT_EQ(ifc->getDefName(), std::string_view("w_if")) << name;
    EXPECT_EQ(getParameterValue(ifc, "W"), width) << name << ": the interface type has W = " << width;

    const hldb::Modport *const mp = its->getModport();
    ASSERT_NE(mp, nullptr) << name << " should select modport mp";
    EXPECT_EQ(mp->getName(), std::string_view("mp")) << name;
    EXPECT_EQ(hldb::findByName<hldb::Modport>("mp", ifc->getModports()), mp)
        << name << ": the modport is the one of the interface the type names";

    // The reference names the interface and the modport as written ("w_if ... .mp"); both resolve.
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, getTop()->getVariables());
    ASSERT_NE(v, nullptr);
    const hldb::AnyCollection *const elements = v->getTypespec()->getPathElems();
    ASSERT_NE(elements, nullptr) << name << ": the type is written as interface.modport";
    ASSERT_EQ(elements->size(), 2u) << name;
    const hldb::InterfaceTypespec *const mpts = hldb::getActual<hldb::InterfaceTypespec>(elements->back());
    ASSERT_NE(mpts, nullptr) << name << ": the modport name resolves to the modport's interface type";
    ASSERT_NE(mpts->getModport(), nullptr) << name;
    EXPECT_EQ(mpts->getModport()->getName(), std::string_view("mp")) << name;
  }
};

// CHK1: virtual w_if #(16).mp v16;
TEST_F(IfVirtualParameterizedModportTest, OrderedParameterValue) { expectVirtualModport("v16", "16", "16"); }

// CHK2: virtual w_if #(.W(4)).mp v4;
TEST_F(IfVirtualParameterizedModportTest, NamedParameterValue) { expectVirtualModport("v4", "4", "4"); }

// CHK3: virtual w_if.mp v8;
TEST_F(IfVirtualParameterizedModportTest, NoParameterValue) { expectVirtualModport("v8", "", "8"); }

// 25.9: the parameter values are part of the interface type, so w_if #(16) and w_if (W = 8) are two
// types, and their modport mp is the modport of each type.
TEST_F(IfVirtualParameterizedModportTest, DistinctModportsPerParameterValue) {
  const hldb::InterfaceTypespec *const its16 = getVarInterface("v16");
  const hldb::InterfaceTypespec *const its8 = getVarInterface("v8");
  ASSERT_NE(its16, nullptr);
  ASSERT_NE(its8, nullptr);
  ASSERT_NE(its16->getModport(), nullptr);
  ASSERT_NE(its8->getModport(), nullptr);
  EXPECT_NE(its16->getModport(), its8->getModport());
}

// CHK4: virtual w_if #(N + 1).mp vn; in module uses_param. An interface type is not a scope, so N is
// looked up from the declaration's own scope (23.9): it is the
// module's localparam, and the modport is still selected.
TEST_F(IfVirtualParameterizedModportTest, ParameterValueNamesTheDeclaringScope) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("uses_param", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module uses_param";
  const hldb::Variable *const vn = hldb::findByName<hldb::Variable>("vn", m->getVariables());
  ASSERT_NE(vn, nullptr);
  const hldb::InterfaceTypespec *const its = hldb::getTypespec<hldb::InterfaceTypespec>(vn);
  ASSERT_NE(its, nullptr);
  ASSERT_NE(its->getModport(), nullptr) << "vn selects modport mp";
  EXPECT_EQ(its->getModport()->getName(), std::string_view("mp"));
  ASSERT_NE(its->getParamAssigns(), nullptr);
  ASSERT_EQ(its->getParamAssigns()->size(), 1u);
  const hldb::Operation *const value = any_cast<hldb::Operation>(its->getParamAssigns()->front()->getRhs());
  ASSERT_NE(value, nullptr) << "the value N + 1";
  ASSERT_NE(value->getOperands(), nullptr);
  const hldb::RefObj *const n = hldb::findByName<hldb::RefObj>("N", value->getOperands());
  ASSERT_NE(n, nullptr);
  const hldb::Parameter *const actual = hldb::getActual<hldb::Parameter>(n);
  ASSERT_NE(actual, nullptr) << "N binds to a parameter";
  EXPECT_EQ(hldb::findByName<hldb::Parameter>("N", m->getParameters()), actual)
      << "N is uses_param's localparam, not a parameter of the interface";
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualParameterizedModportTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
