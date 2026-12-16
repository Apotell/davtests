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

// Test for tests/Google/chapter-22/include_directory/defs.sv (tags: 22.4)
//
// The file is a helper meant to be pulled in by `include. Besides comments
// (lines 1-15) it holds only two text macro definitions:
//
//   17: `define define_var "define_var"
//   18: `define TWO_PLUS_TWO 5
//
// IEEE 1800-2023:
//   - Sec 22.5.1 / Syntax 22-2: each line is a text_macro_definition. No "("
//     follows either name, so neither macro has formal arguments. The macro
//     text is the rest of the line: the string literal "define_var" (quotes
//     included, Sec 5.9) and 5. The name TWO_PLUS_TWO has no meaning: the text
//     is stored verbatim.
//   - Sec 22.5.1: `define may appear outside any design element; a macro is
//     preprocessor text only and declares no parameter, variable or type.
//     Neither macro is used in the file, so nothing is substituted.
//   - Sec 3.12.1: the file forms a compilation unit with no declarations;
//     Sec 23.3.1: with no module there is no top-level module.
//
// Checked:
//   - no error is reported;
//   - the SourceFile records exactly the two `define definitions, each with
//     no arguments, the macro text above and the line it is written on, no
//     macro use, no `include and no other directive;
//   - the compilation unit declares nothing and the design has no design
//     element and no top-level module or program.
//
// Not checked: how the macro text is split into tokens (only their
// concatenation, white space removed, is compared), and the comments.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/identifier.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/source_file.h>
#include <hldb/unit.h>

#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class DefsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "defs.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("defs.sv", m_design->getSourceFiles());
  }

  static const hldb::PreprocMacroDefinition *getMacro(std::string_view name) {
    const hldb::SourceFile *const sourceFile = getSourceFile();
    if (sourceFile == nullptr) return nullptr;
    return hldb::findByName<hldb::PreprocMacroDefinition>(name, sourceFile->getPreprocMacroDefinitions());
  }

  // The macro text, its tokens concatenated with surrounding white space removed.
  static std::string getMacroText(const hldb::PreprocMacroDefinition *macro) {
    std::string text;
    if (const hldb::IdentifierCollection *const tokens = macro->getTokens()) {
      for (const hldb::Identifier *const token : *tokens) text += hldb::trim(token->getName());
    }
    return text;
  }

  // The compilation unit holding the file under test (Sec 3.12.1).
  static const hldb::Unit *getUnit() {
    const hldb::SourceFile *const sourceFile = getSourceFile();
    if ((sourceFile == nullptr) || (m_design->getUnits() == nullptr)) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (hldb::findByName<hldb::SourceFile>(sourceFile->getName(), unit->getSourceFiles()) != nullptr) return unit;
    }
    return nullptr;
  }
};

TEST_F(DefsTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Two `define lines; no `include, no other directive, no macro use.
TEST_F(DefsTest, SourceFileHoldsTwoDefinitionsOnly) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  ASSERT_NE(sourceFile->getPreprocMacroDefinitions(), nullptr);
  EXPECT_EQ(sourceFile->getPreprocMacroDefinitions()->size(), 2u);
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances())) << "neither macro is used in the file";
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes()));
  EXPECT_TRUE(isEmpty(sourceFile->getDirectives()));
}

// Line 17: `define define_var "define_var"
TEST_F(DefsTest, DefineVarMacro) {
  const hldb::PreprocMacroDefinition *const macro = getMacro("define_var");
  ASSERT_NE(macro, nullptr);
  EXPECT_EQ(macro->getType(), vpiPMDDefine);
  EXPECT_TRUE(isEmpty(macro->getArguments())) << "no '(' follows the macro name";
  EXPECT_EQ(getMacroText(macro), std::string_view("\"define_var\""))
      << "the macro text is the string literal, quotes included";
  EXPECT_EQ(macro->getStartLine(), 17u);
}

// Line 18: `define TWO_PLUS_TWO 5
TEST_F(DefsTest, TwoPlusTwoMacro) {
  const hldb::PreprocMacroDefinition *const macro = getMacro("TWO_PLUS_TWO");
  ASSERT_NE(macro, nullptr);
  EXPECT_EQ(macro->getType(), vpiPMDDefine);
  EXPECT_TRUE(isEmpty(macro->getArguments())) << "no '(' follows the macro name";
  EXPECT_EQ(getMacroText(macro), std::string_view("5")) << "the macro text is stored verbatim";
  EXPECT_EQ(macro->getStartLine(), 18u);
}

// Sec 22.5.1: a text macro declares nothing; the unit stays empty.
TEST_F(DefsTest, CompilationUnitIsEmpty) {
  const hldb::Unit *const unit = getUnit();
  ASSERT_NE(unit, nullptr) << "the file should belong to a compilation unit";
  EXPECT_TRUE(isEmpty(unit->getParameters())) << "a text macro is not a parameter";
  EXPECT_TRUE(isEmpty(unit->getVariables())) << "a text macro is not a variable";
  EXPECT_TRUE(isEmpty(unit->getNets()));
  EXPECT_TRUE(isEmpty(unit->getTypedefs()));
  EXPECT_TRUE(isEmpty(unit->getTaskFuncs()));
}

TEST_F(DefsTest, DesignHasNoDesignElements) {
  EXPECT_TRUE(isEmpty(m_design->getAllModules()));
  EXPECT_TRUE(isEmpty(m_design->getAllInterfaces()));
  EXPECT_TRUE(isEmpty(m_design->getAllPrograms()));
  EXPECT_TRUE(isEmpty(m_design->getAllPackages()));
  EXPECT_TRUE(isEmpty(m_design->getAllClasses()));
  EXPECT_TRUE(isEmpty(m_design->getAllUdps()));
  EXPECT_EQ(getTopLevelCount(), 0u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
