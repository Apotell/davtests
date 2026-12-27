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

// Validates that `celldefine / `endcelldefine compiler directives are accepted,
// that both the wrapped and unwrapped modules compile cleanly, and that only
// the wrapped module is tagged as a cell.
//
// IEEE 1800-2023 Sec 22.10: "The directives `celldefine and `endcelldefine
// tag modules as cell modules."
//
// SV source:
//   `celldefine
//   module cd();    // cell module -- used for timing/backannotation
//   endmodule
//   `endcelldefine
//
//   module ncd();   // ordinary module
//   endmodule
//
// HLDB structure:
//   vpiAllModules (2 items):
//     Module name:cd   -- the celldefine-wrapped module
//     Module name:ncd  -- the plain module
//
// The tag is the module's vpiCellInstance flag (getCellInstance()): true for
// cd, false for ncd.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

namespace hlc {

class CompilerDirectivesCelldefine : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-celldefine.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ----
// Both modules present
// ----
TEST_F(CompilerDirectivesCelldefine, TwoModulesExist) {
  ASSERT_NE(m_design->getAllModules(), nullptr);
  EXPECT_EQ(m_design->getAllModules()->size(), 2u) << "design should contain exactly two modules (cd and ncd)";
}

TEST_F(CompilerDirectivesCelldefine, CelldefineModuleExists) {
  EXPECT_NE(hldb::findByDefName<hldb::Module>("cd", m_design->getAllModules()), nullptr)
      << "module 'cd' (inside `celldefine) not found";
}

TEST_F(CompilerDirectivesCelldefine, NoncelldefineModuleExists) {
  EXPECT_NE(hldb::findByDefName<hldb::Module>("ncd", m_design->getAllModules()), nullptr)
      << "module 'ncd' (outside `celldefine) not found";
}

// ----
// Both modules are empty -- no nets, no processes
// ----
TEST_F(CompilerDirectivesCelldefine, CelldefineModuleHasNoNets) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("cd", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty());
}

TEST_F(CompilerDirectivesCelldefine, NoncelldefineModuleHasNoNets) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("ncd", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getNets() || m->getNets()->empty());
}

TEST_F(CompilerDirectivesCelldefine, CelldefineModuleHasNoProcesses) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("cd", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty());
}

TEST_F(CompilerDirectivesCelldefine, NoncelldefineModuleHasNoProcesses) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("ncd", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty());
}

// ----
// Sec 22.10: only the module between `celldefine and `endcelldefine is a cell.
// ----
TEST_F(CompilerDirectivesCelldefine, CelldefineModuleIsCell) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("cd", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(m->getCellInstance()) << "module 'cd' follows `celldefine and is a cell module";
}

TEST_F(CompilerDirectivesCelldefine, NoncelldefineModuleIsNotCell) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("ncd", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  EXPECT_FALSE(m->getCellInstance()) << "module 'ncd' follows `endcelldefine and is not a cell module";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
