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

// IEEE 1800-2023 Sec 25.7.3: "define tasks in one module and call them in another". memMod exports
// Read through modport target (lines 24, 29); modport initiator imports it with the full task
// prototype (line 25), and cpuMod calls it (line 34). The task that runs is found through the
// connections in top, so the call is checked in the elaborated model.
// Source: tests/Google/chapter-25/25.7.3--if_modport_import_exported_task.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/task.h>
#include <hldb/task_decl.h>
#include <hldb/tf_call.h>

#include <string_view>

namespace hlc {

class IfModportImportExportedTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.3--if_modport_import_exported_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfModportImportExportedTaskTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfModportImportExportedTaskTest, InitiatorImportsReadPrototype) {
  // Line 25: "import task Read(input logic [7:0] raddr)"
  const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
  ASSERT_NE(mp, nullptr);
  const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("Read", mp->getIODecls());
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getImportExport(), vpiImported);
  const hldb::TaskDecl *const proto = io->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr) << "the import is not a task prototype";
  ASSERT_NE(proto->getIODecls(), nullptr);
  EXPECT_EQ(proto->getIODecls()->size(), 1u);
}

TEST_F(IfModportImportExportedTaskTest, CpuModCallRunsMemModRead) {
  // Line 34: "initial b.Read(8'h12);" calls the task memMod defines (lines 29-30).
  const hldb::Module *const cpu = hldb::findByDefName<hldb::Module>("cpuMod", m_design->getAllModules());
  ASSERT_NE(cpu, nullptr);
  ASSERT_NE(cpu->getProcesses(), nullptr);
  ASSERT_EQ(cpu->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(cpu->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::TFCall *const call = init->getStmt<hldb::TFCall>();
  ASSERT_NE(call, nullptr) << "line 34 is not a subroutine call";
  EXPECT_EQ(call->getName(), std::string_view("Read"));
  if (m_design->getElaborated()) {
    const hldb::Module *const mem = hldb::findByDefName<hldb::Module>("memMod", m_design->getAllModules());
    ASSERT_NE(mem, nullptr);
    const hldb::Task *const task = hldb::findByName<hldb::Task>("Read", mem->getTaskFuncs());
    ASSERT_NE(task, nullptr);
    EXPECT_EQ(call->getTaskFunc(), task);
  } else {
    EXPECT_EQ(call->getTaskFunc(), nullptr) << "the exporting module is known only from the elaborated connections";
    // Sec 25.7.2, 25.7.3: through modport initiator, b.Read is the task that modport imports (line 25).
    const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
    ASSERT_NE(bus, nullptr);
    const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
    ASSERT_NE(mp, nullptr);
    const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("Read", mp->getIODecls());
    ASSERT_NE(io, nullptr);
    ASSERT_NE(call->getTaskFuncDecl(), nullptr) << "b.Read refers to the prototype modport initiator imports";
    EXPECT_EQ(call->getTaskFuncDecl(), io->getExpr());
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
