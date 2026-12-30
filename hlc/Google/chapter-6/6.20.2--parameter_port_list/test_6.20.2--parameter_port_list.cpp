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

// Spec-based validation of IEEE 1800-2017 ss.6.20.2 parameter port list.
// SV: tests/Google/chapter-6/6.20.2--parameter_port_list.sv
//
//   module top #(p = 12);
//   endmodule
//
// -- ss.6.20.2 rules under test -----------------------------------------------
//
// A module may declare parameters in its parameter port list using #(...):
//   * The parameter port list is the primary mechanism for allowing callers to
//     override parameter values at instantiation (ss.23.2.1.4).
//   * Each entry is a parameter declaration with an optional default value.
//   * 'p = 12' declares parameter 'p' with default constant_expression 12
//     (ss.11.2.1).
//   * Parameters declared in the port list are NOT localparams; they are
//     overridable at instantiation (ss.6.20.2).
//   * HLDB stores the parameter in the module's parameter collection with its
//     default value on the Parameter itself (Parameter::getExpr()), exactly as
//     for body-declared parameters.
//
// -- HLDB tree ----------------------------------------------------------------
//
//   Module name:top
//   +-- getParameters() (AnyCollection, 1 item)
//       +-- [0] Parameter name:"p"  localParam: false
//               expr: Constant { decompile: "12" }
//
// NOTE: a declaration creates no ParamAssign; those carry overrides only.
//
// -- VPI constants ------------------------------------------------------------
//   vpiIntConst = 7    (int constant, vpi_user.h)

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>

#include <string>

namespace hlc {

class ParameterPortListTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.20.2--parameter_port_list.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Parameter *getParameter(const hldb::Design *d, std::string_view name) {
  const hldb::Module *m = getTop(d);
  return (m == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, m->getParameters());
}

// ===========================================================================
// Module
// ===========================================================================

TEST_F(ParameterPortListTest, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

// ===========================================================================
// Parameter collection
// ===========================================================================

TEST_F(ParameterPortListTest, ParameterCollectionExists) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getParameters(), nullptr) << "module 'top' must have a parameter collection";
}

// ss.23.2.1.4: the parameter port list '#(p = 12)' declares exactly one
// parameter on this module.
TEST_F(ParameterPortListTest, ParameterCount) {
  const hldb::Module *m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getParameters(), nullptr);
  EXPECT_EQ(m->getParameters()->size(), 1u) << "module 'top' declares exactly one parameter: p";
}

// ===========================================================================
// Parameter p = 12
// ===========================================================================

TEST_F(ParameterPortListTest, P_Exists) {
  EXPECT_NE(getParameter(m_design, "p"), nullptr) << "'p' not found in parameters";
}

// ss.6.20.2: parameters declared in a parameter port list are overridable and
// must NOT be treated as localparams.
TEST_F(ParameterPortListTest, P_IsNotLocalParam) {
  const hldb::Parameter *p = getParameter(m_design, "p");
  ASSERT_NE(p, nullptr);
  EXPECT_FALSE(p->getLocalParam()) << "ss.6.20.2: '#(p = 12)' declares a parameter, not a localparam";
}

// ss.6.20.2: the default value '12' is a constant_expression (ss.11.2.1)
// stored as a Constant in the parameter's own expression (Parameter::getExpr()).
TEST_F(ParameterPortListTest, P_RhsIsConstant) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr) << "Parameter for 'p' not found";
  EXPECT_NE(pa->getExpr<hldb::Constant>(), nullptr) << "'p = 12': RHS must be a Constant";
}

TEST_F(ParameterPortListTest, P_RhsDecompile) {
  const hldb::Parameter *pa = getParameter(m_design, "p");
  ASSERT_NE(pa, nullptr) << "Parameter for 'p' not found";
  const hldb::Constant *c = pa->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr) << "'p = 12': RHS must be a Constant";
  EXPECT_EQ(std::string(c->getDecompile()), "12") << "'p = 12': decompile must be \"12\"";
}

// 6.20.1: when a module has a parameter port list, a parameter declared in its body is local;
// without one, a body parameter can be overridden.
TEST_F(ParameterPortListTest, BodyParameterIsLocalOnlyWithAPortList) {
  const hldb::Module *const withList = hldb::findByDefName<hldb::Module>("body_local", m_design->getAllModules());
  ASSERT_NE(withList, nullptr);
  const hldb::Parameter *const a = hldb::findByName<hldb::Parameter>("A", withList->getParameters());
  ASSERT_NE(a, nullptr);
  EXPECT_FALSE(a->getLocalParam()) << "A is declared in the parameter port list";
  const hldb::Parameter *const b = hldb::findByName<hldb::Parameter>("B", withList->getParameters());
  ASSERT_NE(b, nullptr);
  EXPECT_TRUE(b->getLocalParam()) << "B is declared in the body of a module with a parameter port list";

  const hldb::Module *const noList = hldb::findByDefName<hldb::Module>("no_port_list", m_design->getAllModules());
  ASSERT_NE(noList, nullptr);
  const hldb::Parameter *const d = hldb::findByName<hldb::Parameter>("D", noList->getParameters());
  ASSERT_NE(d, nullptr);
  EXPECT_FALSE(d->getLocalParam()) << "D is declared in a module without a parameter port list";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
