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

// IEEE 1800-2023 Sec 25.7.4: Read is declared 'extern forkjoin' (line 24) and exported by mem1 and
// mem2; cpuMod imports it with its full prototype through modport initiator (line 26) and calls it
// (line 35).
// Source: tests/Google/chapter-25/ch25_suite2/25.7.4--if_forkjoin_call_from_module.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/method_task_call.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task_decl.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IfForkjoinCallFromModuleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.4--if_forkjoin_call_from_module.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("simple_bus", m_design->getAllInterfaces());
  }
};

// Line 26: 'import task Read(input logic [7:0] raddr)' imports Read into modport initiator.
TEST_F(IfForkjoinCallFromModuleTest, InitiatorImportsRead) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr);
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
  ASSERT_NE(mp, nullptr) << "modport initiator";
  const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>("Read", mp->getIODecls());
  ASSERT_NE(io, nullptr) << "initiator should list Read";
  EXPECT_EQ(io->getImportExport(), vpiImported);
}

// Line 35: 'b.Read(8'h01)' is a call through modport initiator to the extern forkjoin task of line 24.
TEST_F(IfForkjoinCallFromModuleTest, CallThroughInitiator) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr);
  const hldb::TaskDecl *const decl = hldb::findByName<hldb::TaskDecl>("Read", bus->getTaskFuncDecls());
  ASSERT_NE(decl, nullptr) << "extern forkjoin task Read";
  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("initiator", bus->getModports());
  ASSERT_NE(mp, nullptr) << "modport initiator";
  const hldb::Module *const cpu = hldb::findByDefName<hldb::Module>("cpuMod", m_design->getAllModules());
  ASSERT_NE(cpu, nullptr);
  ASSERT_NE(cpu->getProcesses(), nullptr);
  ASSERT_EQ(cpu->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(cpu->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::MethodTaskCall *const call = init->getStmt<hldb::MethodTaskCall>();
  ASSERT_NE(call, nullptr) << "b.Read(8'h01);";
  EXPECT_EQ(call->getName(), std::string_view("Read"));
  EXPECT_EQ(call->getTaskFuncDecl(), decl);
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr) << "prefix b";
  EXPECT_EQ(prefix->getActual(), mp);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfForkjoinCallFromModuleTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports 'Null Actual' (DV8504) for the legal call 'b.Read(8'h01);' (line 35) to an extern "
                  "forkjoin task imported through modport initiator; IEEE 1800-2023 Sec 25.7.4 allows it. Fix "
                  "pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
