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

// IEEE 1800-2023 Sec 25.8, 25.5.4: the interface parameter W (line 23) sizes the modport expression
// '.P(r[W-1:0])' of modport lo (line 25).
// Source: tests/Google/chapter-25/ch25_suite2/25.8--if_param_modport_expr.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/modport.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class IfParamModportExprTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_modport_expr.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Line 25: 'output .P(r[W-1:0])' -- a part-select of r whose left bound is W-1.
TEST_F(IfParamModportExprTest, ModportExprSizedByParam) {
  const hldb::Interface *const ifc = hldb::findByDefName<hldb::Interface>("w_if", m_design->getAllInterfaces());
  ASSERT_NE(ifc, nullptr);
  const hldb::Parameter *const w = hldb::findByName<hldb::Parameter>("W", ifc->getParameters());
  ASSERT_NE(w, nullptr) << "parameter W";
  const hldb::Variable *const r = hldb::findByName<hldb::Variable>("r", ifc->getVariables());
  ASSERT_NE(r, nullptr) << "variable r";
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("lo", ifc->getModports());
  ASSERT_NE(mp, nullptr) << "modport lo";
  const hldb::IODecl *const p = hldb::findByName<hldb::IODecl>("P", mp->getIODecls());
  ASSERT_NE(p, nullptr) << "modport port P";
  EXPECT_EQ(p->getDirection(), vpiOutput);
  const hldb::PartSelect *const sel = p->getExpr<hldb::PartSelect>();
  ASSERT_NE(sel, nullptr) << "r[W-1:0]";
  const hldb::RefObj *const prefix = sel->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr) << "r";
  EXPECT_EQ(prefix->getActual(), r);
  ASSERT_NE(sel->getRange(), nullptr);
  const hldb::Operation *const left = sel->getRange()->getLeftExpr<hldb::Operation>();
  ASSERT_NE(left, nullptr) << "W-1";
  EXPECT_EQ(left->getOpType(), vpiSubOp);
  ASSERT_NE(left->getOperands(), nullptr);
  ASSERT_EQ(left->getOperands()->size(), 2u);
  const hldb::RefObj *const wref = any_cast<hldb::RefObj>(left->getOperands()->at(0));
  ASSERT_NE(wref, nullptr) << "W";
  EXPECT_EQ(wref->getActual(), w);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfParamModportExprTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
