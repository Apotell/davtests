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

// IEEE 1800-2023 Sec 25.7.3: a task can be defined in a module and exported through a modport.
// Modport target exports Read (line 24); memMod, connected through target, defines it with the
// interface port name, "task a.Read;" (line 28).
// The body a module defines is the implementation of the prototype it is declared against: the export
// prototype of modport proto_bus.target (lines 34, 38), or the extern declaration of interface
// extern_bus (lines 44, 49), exported by name (line 45). HLDB links a body to the prototypes it
// implements through its vpiTaskFuncDecl relation.
// Source: tests/Google/chapter-25/25.7.3--if_modport_export_task.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>
#include <hldb/task_decl.h>

#include <string_view>

namespace hlc {

class IfModportExportTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.3--if_modport_export_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Modport *getTarget() {
    const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
    return (bus == nullptr) ? nullptr : hldb::findByName<hldb::Modport>("target", bus->getModports());
  }
};

TEST_F(IfModportExportTaskTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(IfModportExportTaskTest, TargetExportsRead) {
  // Line 24: "modport target (export Read);"
  ASSERT_NE(getTarget(), nullptr);
  const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("Read", getTarget()->getIODecls());
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getImportExport(), vpiExported);
}

TEST_F(IfModportExportTaskTest, MemModDefinesReadThroughPortA) {
  // Line 28: "task a.Read;" is a task of memMod, qualified by the interface port a, which selects the
  // exporting modport target (line 27).
  const hldb::Module *const mem = hldb::findByDefName<hldb::Module>("memMod", m_design->getAllModules());
  ASSERT_NE(mem, nullptr);
  const hldb::Task *const task = hldb::findByName<hldb::Task>("Read", mem->getTaskFuncs());
  ASSERT_NE(task, nullptr);
  const hldb::RefObj *const qualifier = task->getNameQualifier<hldb::RefObj>();
  ASSERT_NE(qualifier, nullptr);
  EXPECT_EQ(qualifier->getName(), std::string_view("a"));
  ASSERT_NE(getTarget(), nullptr);
  EXPECT_EQ(qualifier->getActual(), getTarget());
}

TEST_F(IfModportExportTaskTest, MemMod2WriteImplementsExportPrototype) {
  // Line 34: "modport target (export task Write(input logic [7:0] waddr));"
  // Line 38: "task a.Write(input logic [7:0] waddr);" implements that prototype.
  const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("proto_bus", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("target", bus->getModports());
  ASSERT_NE(mp, nullptr);
  const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("Write", mp->getIODecls());
  ASSERT_NE(io, nullptr);
  EXPECT_EQ(io->getImportExport(), vpiExported);
  const hldb::TaskDecl *const proto = io->getExpr<hldb::TaskDecl>();
  ASSERT_NE(proto, nullptr) << "the export is not a task prototype";

  const hldb::Module *const mem = hldb::findByDefName<hldb::Module>("memMod2", m_design->getAllModules());
  ASSERT_NE(mem, nullptr);
  const hldb::Task *const task = hldb::findByName<hldb::Task>("Write", mem->getTaskFuncs());
  ASSERT_NE(task, nullptr);
  ASSERT_NE(task->getTaskFuncDecls(), nullptr) << "a.Write is not linked to the prototype it implements";
  ASSERT_EQ(task->getTaskFuncDecls()->size(), 1u);
  EXPECT_EQ(task->getTaskFuncDecls()->at(0), proto);
}

TEST_F(IfModportExportTaskTest, MemMod3FetchImplementsExternDeclaration) {
  // Line 44: "extern function int Fetch(input int addr);" exported by name (line 45).
  // Line 49: "function int a.Fetch(input int addr);" implements that declaration.
  const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("extern_bus", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  const hldb::FunctionDecl *const proto = hldb::findByName<hldb::FunctionDecl>("Fetch", bus->getTaskFuncDecls());
  ASSERT_NE(proto, nullptr);
  EXPECT_EQ(proto->getAccessType(), vpiExternAcc);

  const hldb::Module *const mem = hldb::findByDefName<hldb::Module>("memMod3", m_design->getAllModules());
  ASSERT_NE(mem, nullptr);
  const hldb::Function *const func = hldb::findByName<hldb::Function>("Fetch", mem->getTaskFuncs());
  ASSERT_NE(func, nullptr);
  ASSERT_NE(func->getTaskFuncDecls(), nullptr) << "a.Fetch is not linked to the declaration it implements";
  ASSERT_EQ(func->getTaskFuncDecls()->size(), 1u);
  EXPECT_EQ(func->getTaskFuncDecls()->at(0), proto);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
