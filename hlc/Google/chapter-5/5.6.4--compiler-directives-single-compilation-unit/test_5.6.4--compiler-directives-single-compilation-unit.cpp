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

// Compiler directives across the files of one compilation unit (IEEE
// 1800-2023 Sec 5.6.4): "The directive shall remain in effect for the rest of
// the compilation unit (see 3.12.1) unless a different compiler directive
// specifies otherwise." Sec 22.2: "The scope of a compiler directive extends
// from the point where it is processed, across all files processed in the
// current compilation unit, to the point where another compiler directive
// supersedes it or the processing of the compilation unit completes."
// Sec 3.12.1 a): "All files on a given compilation command line make a single
// compilation unit".
//
// The same two files as 5.6.4--compiler-directives-compilation-units, compiled
// without -fileunit, so they make one compilation unit.
//
// SV source, file 1:
//   25: `define UNIT1_MACRO
//   26: `default_nettype none
//   28: module unit1();
// SV source, file 2:
//   21: `ifdef UNIT1_MACRO
//   22: module unit2_macro();
//   24: `else
//   25: module unit2_no_macro();
//   29: module unit2_nettype();
//
// Checked:
//   - UNIT1_MACRO is defined in file 2: only unit2_macro exists.
//   - `default_nettype none applies to the modules of both files.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/vpi_user.h>

namespace hlc {

class CompilerDirectivesSingleCompilationUnit : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-single-compilation-unit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CompilerDirectivesSingleCompilationUnit, MacroReachesNextFile) {
  EXPECT_NE(hldb::findByDefName<hldb::Module>("unit2_macro", m_design->getAllModules()), nullptr)
      << "Sec 22.2: the `define of the first file is in effect in the second file of the same unit";
  EXPECT_EQ(hldb::findByDefName<hldb::Module>("unit2_no_macro", m_design->getAllModules()), nullptr)
      << "Sec 22.2: the `else branch is not taken";
}

TEST_F(CompilerDirectivesSingleCompilationUnit, DefaultNettypeAppliesInItsFile) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("unit1", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'unit1' not found";
  EXPECT_EQ(m->getDefNetType(), vpiNone) << "Sec 22.8: `default_nettype none applies to unit1";
}

TEST_F(CompilerDirectivesSingleCompilationUnit, DefaultNettypeReachesNextFile) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("unit2_nettype", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'unit2_nettype' not found";
  EXPECT_EQ(m->getDefNetType(), vpiNone)
      << "Sec 22.2: `default_nettype none of the first file is in effect in the second file of the same unit";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
