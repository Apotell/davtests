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

// IEEE 1800-2023 Sec 25.7.2: a module connected to the interface without a modport ("omniMod
// omni(sb_intf); // has access to all initiator and target tasks") can call the tasks imported by
// either modport. omniMod calls initiatorRead (line 35) and targetRead (line 36).
// Source: tests/Google/chapter-25/ch25_suite2/25.7.2--if_omni_access_all_tasks.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/if_else.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/method_task_call.h>
#include <hldb/module.h>
#include <hldb/port.h>
#include <hldb/ref_typespec.h>
#include <hldb/task.h>

#include <string_view>

namespace hlc {

class IfOmniAccessAllTasksTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_omni_access_all_tasks.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
  static const hldb::Task *getTask(std::string_view name) {
    const hldb::Interface *const bus = getBus();
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Task>(name, bus->getTaskFuncs());
  }
  static const hldb::Module *getOmni() {
    return hldb::findByDefName<hldb::Module>("omniMod", m_design->getAllModules());
  }
  // The if/else of "always @(posedge b.clk) if (b.mode[0]) b.initiatorRead; else b.targetRead;".
  static const hldb::IfElse *getIfElse() {
    const hldb::Module *const omni = getOmni();
    if ((omni == nullptr) || (omni->getProcesses() == nullptr) || (omni->getProcesses()->size() != 1)) return nullptr;
    const hldb::Always *const al = any_cast<hldb::Always>(omni->getProcesses()->at(0));
    if (al == nullptr) return nullptr;
    const hldb::EventControl *const ec = al->getStmt<hldb::EventControl>();
    return (ec == nullptr) ? nullptr : any_cast<hldb::IfElse>(ec->getStmt());
  }
};

TEST_F(IfOmniAccessAllTasksTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfOmniAccessAllTasksTest, PortBIsSimpleBusWithoutModport) {
  // Line 33: "module omniMod (simple_bus b);" -- interface name only, no modport selected.
  const hldb::Module *const omni = getOmni();
  ASSERT_NE(omni, nullptr);
  const hldb::Port *const b = hldb::findByName<hldb::Port>("b", omni->getPorts());
  ASSERT_NE(b, nullptr);
  ASSERT_NE(b->getTypespec(), nullptr);
  const hldb::InterfaceTypespec *const its = b->getTypespec()->getActual<hldb::InterfaceTypespec>();
  ASSERT_NE(its, nullptr);
  ASSERT_NE(getBus(), nullptr);
  EXPECT_EQ(its->getInterface(), getBus());
  EXPECT_EQ(its->getModport(), nullptr);
}

TEST_F(IfOmniAccessAllTasksTest, CallsInitiatorTask) {
  // Line 35: "b.initiatorRead;" calls the task imported by modport initiator (lines 26-28).
  const hldb::IfElse *const ie = getIfElse();
  ASSERT_NE(ie, nullptr);
  const hldb::MethodTaskCall *const call = any_cast<hldb::MethodTaskCall>(ie->getStmt());
  ASSERT_NE(call, nullptr) << "line 35 is not a task call";
  ASSERT_NE(getTask("initiatorRead"), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getTask("initiatorRead"));
}

TEST_F(IfOmniAccessAllTasksTest, CallsTargetTask) {
  // Line 36: "else b.targetRead;" calls the task imported by modport target (lines 25, 29-30).
  const hldb::IfElse *const ie = getIfElse();
  ASSERT_NE(ie, nullptr);
  const hldb::MethodTaskCall *const call = any_cast<hldb::MethodTaskCall>(ie->getElseStmt());
  ASSERT_NE(call, nullptr) << "line 36 is not a task call";
  ASSERT_NE(getTask("targetRead"), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getTask("targetRead"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
