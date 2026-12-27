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

// Compiler directives and compilation units (IEEE 1800-2023 Sec 5.6.4): "The
// directive shall remain in effect for the rest of the compilation unit (see
// 3.12.1) unless a different compiler directive specifies otherwise." and "A
// compiler directive shall not affect other compilation units."
//
// The two files are compiled as separate compilation units (-fileunit).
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
//   - UNIT1_MACRO is not defined in file 2: only unit2_no_macro exists.
//   - `default_nettype none applies to unit1 (vpiDefNetType none), not to
//     unit2_nettype (vpiDefNetType wire, the default, Sec 22.8).

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/vpi_user.h>

namespace hlc {

class CompilerDirectivesCompilationUnits : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-compilation-units.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CompilerDirectivesCompilationUnits, MacroDoesNotReachOtherUnit) {
  EXPECT_NE(hldb::findByDefName<hldb::Module>("unit2_no_macro", m_design->getAllModules()), nullptr)
      << "Sec 5.6.4: UNIT1_MACRO is not defined in the second compilation unit, so its `else branch is taken";
  EXPECT_EQ(hldb::findByDefName<hldb::Module>("unit2_macro", m_design->getAllModules()), nullptr)
      << "Sec 5.6.4: a `define in one compilation unit shall not affect another";
}

TEST_F(CompilerDirectivesCompilationUnits, DefaultNettypeAppliesInItsUnit) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("unit1", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'unit1' not found";
  EXPECT_EQ(m->getDefNetType(), vpiNone) << "Sec 22.8: `default_nettype none applies to unit1";
}

TEST_F(CompilerDirectivesCompilationUnits, DefaultNettypeDoesNotReachOtherUnit) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("unit2_nettype", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'unit2_nettype' not found";
  EXPECT_EQ(m->getDefNetType(), vpiWire)
      << "Sec 5.6.4: `default_nettype none in another compilation unit shall not apply here";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
