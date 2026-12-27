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

// Validates the `unconnected_drive and `nounconnected_drive compiler
// directives.
//
// IEEE 1800-2023 Sec 22.9: "All unconnected input ports of a module, program
// or interface appearing between the directives `unconnected_drive and
// `nounconnected_drive are pulled up or pulled down instead of the normal
// default." and "When pull1 is specified, all unconnected input ports are
// automatically pulled up."
//
// SV source:
//   18: `unconnected_drive pull1   // set pull-up on unconnected input ports
//   20: module ts();
//   21: endmodule
//   23: `nounconnected_drive       // cancel the pull
//   25: module after_ts();
//   26: endmodule
//
// The drive applies to a module as a whole: it is the module's vpiUnconnDrive
// (getUnconnDrive()), vpiPull1 for ts and vpiHighZ (no default drive) for
// after_ts. The directives produce no other nodes.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/vpi_user.h>

namespace hlc {

class CompilerDirectivesUnconnectedDrive : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-unconnected-drive.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("ts", d->getAllModules());
}

// ----
// Both directives are consumed without error; the module compiles cleanly.
// ----
TEST_F(CompilerDirectivesUnconnectedDrive, ModuleExists) {
  ASSERT_NE(getTop(m_design), nullptr) << "module 'ts' not found";
}

TEST_F(CompilerDirectivesUnconnectedDrive, ModuleIsEmpty) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty());
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty());
}

// ----
// The directives produce no attributes on the module.
// ----
TEST_F(CompilerDirectivesUnconnectedDrive, ModuleHasNoAttributes) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getAttributes() || m->getAttributes()->empty())
      << "`unconnected_drive should not produce attribute nodes";
}

// ----
// Sec 22.9: the module between `unconnected_drive pull1 and
// `nounconnected_drive pulls its unconnected inputs up; the module after
// `nounconnected_drive has no default drive.
// ----
TEST_F(CompilerDirectivesUnconnectedDrive, DriveIsPull1) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(m->getUnconnDrive(), vpiPull1) << "module 'ts' follows `unconnected_drive pull1";
}

TEST_F(CompilerDirectivesUnconnectedDrive, DriveAfterNounconnectedDriveIsHighZ) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("after_ts", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'after_ts' not found";
  EXPECT_EQ(m->getUnconnDrive(), vpiHighZ) << "module 'after_ts' follows `nounconnected_drive";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
