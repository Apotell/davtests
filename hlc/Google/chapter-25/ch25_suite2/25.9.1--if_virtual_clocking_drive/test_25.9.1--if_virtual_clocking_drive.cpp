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

// IEEE 1800-2023 Sec 25.9.1, 25.9.2: through a virtual interface of an interface without modports,
// its clocking block is referenced with dot notation. Line 32 'v.sb.b <= 0;' drives the clocking
// output b (line 26) of clocking block sb.
// Source: tests/Google/chapter-25/ch25_suite2/25.9.1--if_virtual_clocking_drive.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/clocking_block.h>
#include <hldb/clocking_io_decl.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task.h>

#include <gtest/gtest.h>

namespace hlc {

class IfVirtualClockingDriveTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9.1--if_virtual_clocking_drive.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Line 32: the target of 'v.sb.b <= 0;' is the clocking signal b of clocking block sb.
TEST_F(IfVirtualClockingDriveTest, DriveTargetsClockingOutput) {
  const hldb::Interface *const bus = hldb::findByDefName<hldb::Interface>("SyncBus", m_design->getAllInterfaces());
  ASSERT_NE(bus, nullptr);
  const hldb::ClockingBlock *const sb = hldb::findByName<hldb::ClockingBlock>("sb", bus->getClockingBlocks());
  ASSERT_NE(sb, nullptr) << "clocking sb";
  const hldb::ClockingIODecl *const b = hldb::findByName<hldb::ClockingIODecl>("b", sb->getClockingIODecls());
  ASSERT_NE(b, nullptr) << "clocking output b";

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Task *const task = hldb::findByName<hldb::Task>("do_it", top->getTaskFuncs());
  ASSERT_NE(task, nullptr) << "task do_it";
  const hldb::Any *stmt = task->getStmt();
  if (const hldb::Begin *const blk = any_cast<hldb::Begin>(stmt)) {
    stmt = ((blk->getStmts() == nullptr) || blk->getStmts()->empty()) ? nullptr : blk->getStmts()->at(0);
  }
  const hldb::Assignment *const drive = any_cast<hldb::Assignment>(stmt);
  ASSERT_NE(drive, nullptr) << "v.sb.b <= 0;";
  const hldb::RefObj *const lhs = drive->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "v.sb.b";
  EXPECT_EQ(lhs->getActual(), b);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualClockingDriveTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
