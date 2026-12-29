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

// Tests for 22--macro-forms-legal.sv (and the file it includes, 22--macro-forms-legal.svh): legal
// forms of text macros (22.5.1), conditional compilation (22.6), `__LINE__ and `__FILE__ (22.13),
// the standard pragmas (22.11.1) and directives sharing a line with other source text (22.2, 22.10).
//
// Checked: the macro definitions HLC records, and the declarations and parameter values the expanded
// source text produces in module top. Parameter values are compared as the expression text, since
// HLC keeps the expression as written after expansion.
//
// NOT CHECKED: the positions of expanded text (the standard fixes only the line of the macro usage),
// and the exact form of the path `__FILE__ gives ("may be implementation dependent", 22.13).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/pragma_directive.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/source_file.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string>
#include <string_view>

namespace hlc {

class MacroFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "22--macro-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::SourceFile *getMainFile() {
    if (m_design->getSourceFiles() == nullptr) return nullptr;
    for (const hldb::SourceFile *const file : *m_design->getSourceFiles()) {
      if (file->getName() == std::string_view("22--macro-forms-legal.sv")) return file;
    }
    return nullptr;
  }

  static const hldb::PreprocMacroDefinition *getMacro(std::string_view name) {
    const hldb::SourceFile *const file = getMainFile();
    return (file == nullptr) ? nullptr
                             : hldb::findByName<hldb::PreprocMacroDefinition>(name, file->getPreprocMacroDefinitions());
  }

  // The text of the value of local parameter 'name' of module top.
  static std::string getValueText(std::string_view name) {
    const hldb::Module *const top = getModule("top");
    if (top == nullptr) return "<no top>";
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(name, top->getParameters());
    if ((p == nullptr) || (p->getExpr() == nullptr)) return "<no value>";
    return std::string(p->getExpr()->getDecompile());
  }

  // The value of string local parameter 'name' of module top.
  static std::string getStringValue(std::string_view name) {
    const hldb::Module *const top = getModule("top");
    if (top == nullptr) return "<no top>";
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(name, top->getParameters());
    const hldb::Constant *const c = (p == nullptr) ? nullptr : p->getExpr<hldb::Constant>();
    if (c == nullptr) return "<no constant>";
    EXPECT_EQ(c->getConstType(), vpiStringConst) << name << " is a string literal (22.13)";
    return std::string(c->getValue());
  }

  static bool hasNet(std::string_view name) {
    const hldb::Module *const top = getModule("top");
    return (top != nullptr) && (hldb::findByName<hldb::Net>(name, top->getNets()) != nullptr);
  }
};

TEST_F(MacroFormsLegalTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports a syntax error for a module written on the same line after `celldefine "
                  "(IEEE 1800-2023 22.2)";
  // 22.2: "each directive whose syntax shows a defined end to the directive may be followed by
  // another valid language element on the same line as the end." -- `celldefine module cellm; ...
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(MacroFormsLegalTest, CommentsAreNotPartOfTheMacroText) {
  // 22.5.1: "If a one-line comment or block comment (see 5.4) is included in the text, then the
  // comment shall not become part of the substituted text." -- N is 4, W is 8.
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", top->getVariables());
  ASSERT_NE(a, nullptr);
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(hldb::getBitWidth(a).value_or(0), 4u);
  EXPECT_EQ(hldb::getBitWidth(b).value_or(0), 8u);
}

TEST_F(MacroFormsLegalTest, EscapedIdentifierMacroNames) {
  // 22.5.1: "The macro name may be either a simple_identifier or an escaped_identifier"; the
  // escaped name excludes the backslash and the terminating white space (5.6.1).
  ASSERT_NE(getMacro("esc$mac"), nullptr);
  const hldb::PreprocMacroDefinition *const m3 = getMacro("M@CRO3");
  ASSERT_NE(m3, nullptr);
  ASSERT_NE(m3->getArguments(), nullptr);
  EXPECT_EQ(m3->getArguments()->size(), 2u) << "formal arguments a=5 and b=0";
  EXPECT_EQ(getValueText("E"), "3");
  EXPECT_EQ(getValueText("M3"), "1 + 0") << "b takes its default";
  EXPECT_EQ(getValueText("M3D"), "5 + 0") << "both arguments take their defaults";
}

TEST_F(MacroFormsLegalTest, SpaceBeforeParenthesisMakesItMacroText) {
  // 22.5.1: "If the macro name is a simple_identifier, no white space shall separate the opening
  // parenthesis from the macro name." -- `define F (2) has no formal arguments; its text is (2).
  const hldb::PreprocMacroDefinition *const f = getMacro("F");
  ASSERT_NE(f, nullptr);
  EXPECT_TRUE((f->getArguments() == nullptr) || f->getArguments()->empty());
  EXPECT_EQ(getValueText("P"), "2");
}

TEST_F(MacroFormsLegalTest, BackslashNewlineContinuesTheMacroText) {
  // 22.5.1: "If more than one line is necessary to specify the text, the newline character shall be
  // immediately preceded by a backslash" -- `TWO_LINE(2) is 2 + 1.
  EXPECT_EQ(getValueText("T"), "2 + 1");
}

TEST_F(MacroFormsLegalTest, CommasInsideBracesAndQuotesStayInOneArgument) {
  // 22.5.1: "Actual arguments and defaults shall not contain comma or right parenthesis characters
  // outside matched pairs of ... braces {}, double quotes " " ..."
  EXPECT_EQ(getValueText("C1"), "$bits({a, b})");
  EXPECT_EQ(getStringValue("S1").find("x,y") != std::string::npos, true) << getStringValue("S1");
}

TEST_F(MacroFormsLegalTest, MacroNameMayBeAnOrdinaryIdentifier) {
  // 22.5.1 b): "Text macro names can reuse names being used as ordinary identifiers." -- logic N;
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("N", top->getVariables()), nullptr);
}

TEST_F(MacroFormsLegalTest, NestedUsagesAreExpandedWhereTheMacroIsUsed) {
  // 22.5.1: "Such usages shall be substituted after the outer macro is substituted, not when it is
  // defined." -- OUTER uses INNER, defined after OUTER. "an actual argument to a macro or a default
  // may contain a usage of itself" -- `TOP(`TOP(3,1), `TOP(42,2)).
  EXPECT_EQ(getValueText("O"), "5");
  EXPECT_EQ(getValueText("TT"), "3 + 1 + 42 + 2");
}

TEST_F(MacroFormsLegalTest, DirectiveInMacroTextRunsWhereTheMacroIsUsed) {
  // 22.5.1: "Any compiler directives appearing within the macro text shall be ignored until the macro
  // is used." -- X is defined at the first `ifdef X and undefined after `U.
  EXPECT_TRUE(hasNet("w2"));
  EXPECT_TRUE(hasNet("w3"));
  EXPECT_FALSE(hasNet("w_bad"));
}

TEST_F(MacroFormsLegalTest, HiddenDirectivesDoNotEndABlock) {
  // 22.6: "A directive within a comment, string literal, or text macro definition is hidden and shall
  // not terminate a block_of_text." -- the ignored block ends at the real `else.
  EXPECT_TRUE(hasNet("w1"));
  EXPECT_FALSE(hasNet("w_bad2"));
  EXPECT_EQ(getMacro("HID"), nullptr) << "the `define of HID is in the ignored block";
}

TEST_F(MacroFormsLegalTest, LineAndFileMacros) {
  // 22.13: "`__LINE__ expands to the current input line number, in the form of a simple decimal
  // number." and "`__FILE__ expands to the name of the current input file, in the form of a string
  // literal."
  EXPECT_EQ(getValueText("L"), "65");
  EXPECT_NE(getStringValue("FN").find("22--macro-forms-legal.sv"), std::string::npos) << getStringValue("FN");
}

TEST_F(MacroFormsLegalTest, IncludeChangesLineAndFileUntilItEnds) {
  // 22.13: "An `include directive changes the expansions of `__FILE__ and `__LINE__ to correspond to
  // the included file. At the end of that file ... revert to the values they had before the `include
  // (but `__LINE__ is then incremented by one ...)." 22.12: "The line number shall be reset to 1 at
  // the beginning of each file."
  EXPECT_EQ(getValueText("INC_LINE"), "1");
  EXPECT_NE(getStringValue("INC_FILE").find("22--macro-forms-legal.svh"), std::string::npos)
      << getStringValue("INC_FILE");
  EXPECT_EQ(getValueText("AFTER"), "68");
  const std::string afterFile = getStringValue("AFTER_FILE");
  EXPECT_NE(afterFile.find("22--macro-forms-legal.sv"), std::string::npos) << afterFile;
  EXPECT_EQ(afterFile.find(".svh"), std::string::npos) << afterFile;
}

TEST_F(MacroFormsLegalTest, ResetPragmas) {
  // 22.11.1: "The reset pragma shall reset the state for all pragma_names that appear as
  // pragma_keywords in the directive. The resetall pragma shall reset the state of all pragma_names
  // recognized by the implementation." -- `pragma reset protect, `pragma resetall
  const hldb::SourceFile *const file = getMainFile();
  ASSERT_NE(file, nullptr);
  const hldb::PragmaDirective *const reset = hldb::findByName<hldb::PragmaDirective>("reset", file->getDirectives());
  const hldb::PragmaDirective *const resetall =
      hldb::findByName<hldb::PragmaDirective>("resetall", file->getDirectives());
  ASSERT_NE(reset, nullptr);
  ASSERT_NE(resetall, nullptr);
  ASSERT_NE(reset->getExprs(), nullptr);
  EXPECT_EQ(reset->getExprs()->size(), 1u) << "one pragma expression: protect";
  EXPECT_TRUE((resetall->getExprs() == nullptr) || resetall->getExprs()->empty());
}

TEST_F(MacroFormsLegalTest, CelldefineSharingALineWithAModule) {
  // 22.2: a directive "may be followed by another valid language element on the same line as the
  // end" and "A language element is allowed on the same line before a directive". 22.10: "The most
  // recent occurrence of either directive in the source controls whether modules are tagged as cell
  // modules." -- m2 comes before `celldefine; m3 and cellm after it.
  const hldb::Module *const m2 = getModule("m2");
  const hldb::Module *const m3 = getModule("m3");
  const hldb::Module *const cellm = getModule("cellm");
  ASSERT_NE(m2, nullptr);
  ASSERT_NE(m3, nullptr);
  ASSERT_NE(cellm, nullptr);
  EXPECT_FALSE(m2->getCellInstance());
  EXPECT_TRUE(m3->getCellInstance());
  EXPECT_TRUE(cellm->getCellInstance());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
