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

// IEEE 1800-2023 Sec 25.7 / 25.7.2: in a modport, import can use a subroutine prototype instead of
// just the identifier. Modport initiator imports "task initiatorRead(input logic [7:0] raddr)"
// (line 26); the prototype matches the task defined in the interface (line 27), and cpuMod,
// connected through the modport, calls it (line 35).
// Source: tests/Google/chapter-25/ch25_suite2/25.7.2--if_modport_import_prototype.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/method_task_call.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/task.h>
#include <hldb/task_decl.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class IfModportImportPrototypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_modport_import_prototype.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
  static const hldb::Task *getTask() {
    const hldb::Interface *const bus = getBus();
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Task>("initiatorRead", bus->getTaskFuncs());
  }
  // The "import task initiatorRead(...)" item of modport initiator.
  static const hldb::IODecl *getImport() {
    const hldb::Interface *const bus = getBus();
    if (bus == nullptr) return nullptr;
    const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
    return (mp == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>("initiatorRead", mp->getIODecls());
  }
  // The call statement of "always @(posedge b.clk) b.initiatorRead(raddr);".
  static const hldb::MethodTaskCall *getCall() {
    const hldb::Module *const cpu = hldb::findByDefName<hldb::Module>("cpuMod", m_design->getAllModules());
    if ((cpu == nullptr) || (cpu->getProcesses() == nullptr) || (cpu->getProcesses()->size() != 1)) return nullptr;
    const hldb::Always *const al = any_cast<hldb::Always>(cpu->getProcesses()->at(0));
    if (al == nullptr) return nullptr;
    const hldb::EventControl *const ec = al->getStmt<hldb::EventControl>();
    return (ec == nullptr) ? nullptr : any_cast<hldb::MethodTaskCall>(ec->getStmt());
  }
};

TEST_F(IfModportImportPrototypeTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfModportImportPrototypeTest, InitiatorImportsInitiatorRead) {
  // Line 26: "import task initiatorRead(...)" is an import item of modport initiator.
  const hldb::IODecl *const io = getImport();
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getImportExport(), vpiImported);
}

TEST_F(IfModportImportPrototypeTest, ImportIsTaskPrototypeWithInputRaddr) {
  // Line 26: the prototype declares one argument, "input logic [7:0] raddr".
  const hldb::IODecl *const io = getImport();
  ASSERT_NE(io, nullptr);
  const hldb::TaskDecl *const proto = io->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr) << "the import is not a task prototype";
  ASSERT_NE(proto->getIODecls(), nullptr);
  ASSERT_EQ(proto->getIODecls()->size(), 1u);
  const hldb::IODecl *const arg = proto->getIODecls()->at(0);
  EXPECT_EQ(arg->getName(), std::string_view("raddr"));
  EXPECT_EQ(arg->getDirection(), vpiInput);
}

TEST_F(IfModportImportPrototypeTest, PrototypeRefersToInterfaceTask) {
  // Lines 26-27: the prototype declares the task that the interface defines.
  const hldb::IODecl *const io = getImport();
  ASSERT_NE(io, nullptr);
  const hldb::TaskDecl *const proto = io->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr);
  ASSERT_NE(getTask(), nullptr);
  EXPECT_EQ(proto->getTaskFunc(), getTask());
}

TEST_F(IfModportImportPrototypeTest, CpuModCallsImportedTask) {
  // Line 35: "b.initiatorRead(raddr);" calls the interface task of lines 27-29.
  const hldb::MethodTaskCall *const call = getCall();
  ASSERT_NE(call, nullptr) << "line 35 is not a task call";
  EXPECT_EQ(call->getName(), std::string_view("initiatorRead"));
  ASSERT_NE(getTask(), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getTask());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
