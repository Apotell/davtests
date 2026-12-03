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

// IEEE 1800-2023 Sec 25.10: a modport restricts access through a port connection or a virtual
// interface, but "objects that are not permissible to be listed in a modport shall remain accessible".
// Line 32 't = v.True;' reads the localparam True (line 25) through 'virtual ebus_i.mp v' (line 30).
// Source: tests/Google/chapter-25/ch25_suite2/25.10--if_localparam_via_virtual_modport.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

namespace hlc {

class IfLocalparamViaVirtualModportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.10--if_localparam_via_virtual_modport.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Line 32: 'v.True' is the interface localparam True.
TEST_F(IfLocalparamViaVirtualModportTest, LocalparamThroughVirtual) {
  const hldb::Interface *const ebus = hldb::findByDefName<hldb::Interface>("ebus_i", m_design->getAllInterfaces());
  ASSERT_NE(ebus, nullptr);
  const hldb::Parameter *const trueParam = hldb::findByName<hldb::Parameter>("True", ebus->getParameters());
  ASSERT_NE(trueParam, nullptr) << "localparam True";
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Assignment *const asgn = init->getStmt<hldb::Assignment>();
  ASSERT_NE(asgn, nullptr) << "t = v.True;";
  const hldb::RefObj *const rhs = asgn->getRhs<hldb::RefObj>();
  ASSERT_NE(rhs, nullptr) << "v.True";
  EXPECT_EQ(rhs->getActual(), trueParam);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfLocalparamViaVirtualModportTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
