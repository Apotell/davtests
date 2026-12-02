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
// Source: tests/Google/chapter-25/ch25_suite2/25.7.3--if_modport_export_task.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
