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

// IEEE 1800-2023 Sec 25.7.2: the modport can be selected in the instance ("memMod
// mem(sb_intf.target); // only has access to the target tasks"). memMod calls targetRead (line
// 30), which modport target imports.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.2--if_modport_conn_import_task.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/method_task_call.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>

#include <string_view>

namespace hlc {

class IfModportConnImportTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_modport_conn_import_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
};

TEST_F(IfModportConnImportTaskTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfModportConnImportTaskTest, InstanceConnectsModportTarget) {
  // Line 35: "memMod mem(sb_intf.target);"
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const mem = hldb::findByName<hldb::RefInstance>("mem", top->getRefInstances());
  ASSERT_NE(mem, nullptr);
  ASSERT_NE(mem->getArguments(), nullptr);
  ASSERT_EQ(mem->getArguments()->size(), 1u);
  const hldb::RefObj *const high = mem->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(high, nullptr);
  ASSERT_NE(getBus(), nullptr);
  const hldb::Modport *const target = hldb::findByName<hldb::Modport>("target", getBus()->getModports());
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(high->getActual(), target);
}

TEST_F(IfModportConnImportTaskTest, MemModCallsTargetRead) {
  // Line 30: "initial a.targetRead;" calls the interface task of lines 25-26.
  const hldb::Module *const mem = hldb::findByDefName<hldb::Module>("memMod", m_design->getAllModules());
  ASSERT_NE(mem, nullptr);
  ASSERT_NE(mem->getProcesses(), nullptr);
  ASSERT_EQ(mem->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(mem->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::MethodTaskCall *const call = init->getStmt<hldb::MethodTaskCall>();
  ASSERT_NE(call, nullptr) << "line 30 is not a task call";
  ASSERT_NE(getBus(), nullptr);
  const hldb::Task *const task = hldb::findByName<hldb::Task>("targetRead", getBus()->getTaskFuncs());
  ASSERT_NE(task, nullptr);
  EXPECT_EQ(call->getTaskFunc(), task);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
