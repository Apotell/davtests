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

// Tests for 5.6.4--compilation-unit-scope.sv and 5.6.4--compilation-unit-scope-other.sv, compiled
// with -fileunit so that each file is its own compilation unit (3.12.1).
//
// The first file ends with `default_nettype none, `define CU_A and `celldefine in force. 5.6.4:
// "The directive shall remain in effect for the rest of the compilation unit ... A compiler
// directive shall not affect other compilation units."
//
// Checked: in the second file CU_A is not defined (module ub is compiled, not ub_defined), the
// default net type is wire (22.8) and ub is not a cell module (22.10); the first file's module
// carries its own directives.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class CompilationUnitScopeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compilation-unit-scope.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(CompilationUnitScopeTest, DirectivesApplyInTheirOwnUnit) {
  const hldb::Module *const ua = getModule("ua");
  ASSERT_NE(ua, nullptr);
  EXPECT_EQ(ua->getDefNetType(), vpiNone);
  EXPECT_TRUE(ua->getCellInstance());
}

TEST_F(CompilationUnitScopeTest, MacroOfAnotherUnitIsNotDefined) {
  EXPECT_NE(getModule("ub"), nullptr) << "`ifdef CU_A must take the `else branch in the second unit";
  EXPECT_EQ(getModule("ub_defined"), nullptr) << "CU_A is defined only in the first unit";
}

TEST_F(CompilationUnitScopeTest, DefaultNettypeOfAnotherUnitDoesNotApply) {
  const hldb::Module *const ub = getModule("ub");
  ASSERT_NE(ub, nullptr);
  EXPECT_EQ(ub->getDefNetType(), vpiWire);
}

TEST_F(CompilationUnitScopeTest, CelldefineOfAnotherUnitDoesNotApply) {
  const hldb::Module *const ub = getModule("ub");
  ASSERT_NE(ub, nullptr);
  EXPECT_FALSE(ub->getCellInstance());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
