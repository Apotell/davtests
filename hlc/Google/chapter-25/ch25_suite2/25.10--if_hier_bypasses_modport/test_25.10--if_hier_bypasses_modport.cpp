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

// IEEE 1800-2023 Sec 25.10: access to objects declared in an interface is available by hierarchical
// name "regardless of the existence of any declared modports". sub is connected through modport mp
// (line 26), which does not list I (line 24), yet line 30 'Top.ebus.I = 0;' writes I by its
// hierarchical name.
// Source: tests/Google/chapter-25/ch25_suite2/25.10--if_hier_bypasses_modport.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class IfHierBypassesModportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.10--if_hier_bypasses_modport.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Line 30: the target of 'Top.ebus.I = 0;' is the interface variable I.
TEST_F(IfHierBypassesModportTest, HierRefBindsToVariable) {
  const hldb::Interface *const ebus = hldb::findByDefName<hldb::Interface>("ebus_i", m_design->getAllInterfaces());
  ASSERT_NE(ebus, nullptr);
  const hldb::Variable *const varI = hldb::findByName<hldb::Variable>("I", ebus->getVariables());
  ASSERT_NE(varI, nullptr) << "integer I";
  const hldb::Module *const sub = hldb::findByDefName<hldb::Module>("sub", m_design->getAllModules());
  ASSERT_NE(sub, nullptr);
  ASSERT_NE(sub->getProcesses(), nullptr);
  ASSERT_EQ(sub->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(sub->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Assignment *const asgn = init->getStmt<hldb::Assignment>();
  ASSERT_NE(asgn, nullptr) << "Top.ebus.I = 0;";
  const hldb::RefObj *const lhs = asgn->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "Top.ebus.I";
  EXPECT_EQ(lhs->getActual(), varI);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfHierBypassesModportTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
