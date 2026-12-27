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

// Validates that a macro defined on the command line is visible to `ifdef
// (IEEE 1800-2023 Sec 22.6).
//
// SV source:
//   18: `ifdef TEST_VAR
//   19: `else
//   20: TEST_VAR parsed not correctly from template
//   21: `endif
//
// The fixture's block comment asks for `:defines: TEST_VAR`; the command file
// passes it as +define+TEST_VAR. So `ifdef TEST_VAR is true, its (empty)
// branch is compiled and the `else branch -- text that is not SystemVerilog --
// is skipped and never parsed.
//
// HLDB structure:
//   SourceFile
//     vpiPreprocMacroCondition (3 items):
//       PreprocMacroCondition name:TEST_VAR  vpiPMCType: ifdef  taken
//       PreprocMacroCondition                vpiPMCType: else   not taken
//       PreprocMacroCondition                vpiPMCType: endif
//   No module: the file declares none.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/module.h>
#include <hldb/preproc_macro_condition.h>
#include <hldb/source_file.h>

namespace hlc {

class CompilerDirectivesPreprocessorMacro0 : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-preprocessor-macro_0.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::PreprocMacroCondition *findCondition(const hldb::Design *design, int32_t type) {
  if ((design->getSourceFiles() == nullptr) || design->getSourceFiles()->empty()) return nullptr;
  const hldb::SourceFile *const sf = design->getSourceFiles()->at(0);
  if (sf->getPreprocMacroConditions() == nullptr) return nullptr;
  for (const hldb::PreprocMacroCondition *condition : *sf->getPreprocMacroConditions()) {
    if (condition->getType() == type) return condition;
  }
  return nullptr;
}

// ----
// With TEST_VAR defined, the file compiles: the `else text is skipped.
// ----
TEST_F(CompilerDirectivesPreprocessorMacro0, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(CompilerDirectivesPreprocessorMacro0, DesignHasOneSourceFile) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  EXPECT_EQ(m_design->getSourceFiles()->size(), 1u);
}

TEST_F(CompilerDirectivesPreprocessorMacro0, DesignHasNoModules) {
  EXPECT_TRUE((m_design->getAllModules() == nullptr) || m_design->getAllModules()->empty())
      << "the file declares no module";
}

// ----
// Sec 22.6: `ifdef TEST_VAR tests the command-line define and is taken.
// ----
TEST_F(CompilerDirectivesPreprocessorMacro0, IfdefOfCommandLineDefineIsTaken) {
  const hldb::PreprocMacroCondition *const ifdef = findCondition(m_design, vpiPMCIfdef);
  ASSERT_NE(ifdef, nullptr) << "`ifdef TEST_VAR not found";
  EXPECT_EQ(ifdef->getName(), std::string_view("TEST_VAR"));
  EXPECT_EQ(ifdef->getStartLine(), 18u);
  EXPECT_TRUE(ifdef->getTaken()) << "TEST_VAR is defined on the command line";
}

// ----
// Sec 22.6: once the `ifdef branch is taken, the `else branch is not.
// ----
TEST_F(CompilerDirectivesPreprocessorMacro0, ElseBranchIsNotTaken) {
  const hldb::PreprocMacroCondition *const elseBranch = findCondition(m_design, vpiPMCElse);
  ASSERT_NE(elseBranch, nullptr) << "`else not found";
  EXPECT_EQ(elseBranch->getStartLine(), 19u);
  EXPECT_FALSE(elseBranch->getTaken());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
