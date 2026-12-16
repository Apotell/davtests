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

// Validates that `define, `undef, `ifdef/`ifndef/`elsif/`else/`endif, and
// `undefineall are all recognised, and that the preprocessor correctly selects
// branches and records macro events on the SourceFile.
//
// SV source (preprocessor logic):
//   `define XXX 1          // (1) define XXX
//   `ifdef XXX             // true  (XXX is defined)
//     `undef XXX           // (2) undef XXX
//   `elsif YYY             // skipped (ifdef was taken)
//     `define XXX 0        // skipped
//   `endif
//   `ifndef YYY            // true  (YYY is not defined after undef)
//     `define YYY 0        // (3) define YYY
//   `else                  // skipped
//     `define XXX 0        // skipped
//   `endif
//   `undefineall           // (4) clear all macros
//   module d();
//   endmodule
//
// HLDB: every macro directive of the file is recorded, taken or not, in the
// branch it is written in: a directive written in a conditional branch is listed
// by the PreprocMacroCondition opening that branch, one written outside any
// branch by the SourceFile. The directive itself is owned by the Design and has
// no taken flag: it takes effect where the branch or file listing it is compiled
// (their getTaken()). The source has 6 (lines 16, 19, 21, 25, 27, 30); 4 of them
// are in compiled text, in this order:
//   [0] name:"XXX", has body tokens  (`define XXX 1, line 16)
//   [1] name:"XXX", no body tokens   (`undef XXX, line 19 -- no body)
//   [2] name:"YYY", has body tokens  (`define YYY 0, line 25)
//   [3] name:""  , no body tokens    (`undefineall, line 30 -- no name)
//
// Distinguishing the three directive kinds via getTokens():
//   `define      -- name is non-empty AND getTokens() != nullptr
//   `undef       -- name is non-empty AND getTokens() == nullptr
//   `undefineall -- name is empty

#include <hlc/Common/Session.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/module.h>
#include <hldb/preproc_macro_condition.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/source_file.h>

#include <string_view>
#include <vector>

namespace hlc {

class CompilerDirectivesDefine : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-define.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::SourceFile *getSourceFile(const hldb::Design *d) {
  return hldb::findByName<hldb::SourceFile>("5.6.4--compiler-directives-define.sv", d->getSourceFiles());
}

// The macro directives in compiled text, in source order (Sec 22.6).
static std::vector<const hldb::PreprocMacroDefinition *> getTakenMacros(const hldb::Design *d) {
  return hldb::getPreprocDirectives<hldb::PreprocMacroDefinition>(getSourceFile(d), true);
}

static const hldb::PreprocMacroDefinition *getMacro(const hldb::Design *d, std::size_t idx) {
  const std::vector<const hldb::PreprocMacroDefinition *> macros = getTakenMacros(d);
  return (idx < macros.size()) ? macros[idx] : nullptr;
}

// ---------------------------------------------------------------------------
// Module
// ---------------------------------------------------------------------------
TEST_F(CompilerDirectivesDefine, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("d", m_design->getAllModules()), nullptr) << "module 'd' not found";
}

// ---------------------------------------------------------------------------
// 4 of the 6 macro directives are in compiled text
// ---------------------------------------------------------------------------
TEST_F(CompilerDirectivesDefine, FourMacroEventsRecorded) {
  const hldb::SourceFile *const sf = getSourceFile(m_design);
  ASSERT_NE(sf, nullptr);
  EXPECT_EQ(getTakenMacros(m_design).size(), 4u)
      << "expected 4 macro events in compiled text (`define XXX, `undef XXX, `define YYY, `undefineall)";
  EXPECT_EQ(hldb::getPreprocDirectives<hldb::PreprocMacroDefinition>(sf).size(), 6u)
      << "the 2 `define XXX 0 of the skipped branches are recorded too, untaken";
}

// Sec 22.6: the directives outside any branch are the file's; those written in
// a branch are held by the condition opening it.
TEST_F(CompilerDirectivesDefine, MacroDirectivesAreNestedInTheirBranch) {
  const hldb::SourceFile *const sf = getSourceFile(m_design);
  ASSERT_NE(sf, nullptr);

  // The file is compiled, so the two directives written outside any branch take effect.
  EXPECT_TRUE(sf->getTaken());
  const hldb::PreprocMacroDefinitionCollection *const outer = sf->getPreprocMacroDefinitions();
  ASSERT_NE(outer, nullptr);
  ASSERT_EQ(outer->size(), 2u) << "`define XXX 1 (line 16) and `undefineall (line 30)";
  EXPECT_EQ(outer->at(0)->getStartLine(), 16u);
  EXPECT_EQ(outer->at(0)->getParent(), static_cast<const hldb::Any *>(m_design)) << "owned by the design";
  EXPECT_EQ(outer->at(1)->getStartLine(), 30u);
  EXPECT_EQ(outer->at(1)->getParent(), static_cast<const hldb::Any *>(m_design)) << "owned by the design";

  // Conditions in source order: `ifdef XXX, `elsif YYY, `endif, `ifndef YYY, `else, `endif.
  const hldb::PreprocMacroConditionCollection *const conditions = sf->getPreprocMacroConditions();
  ASSERT_NE(conditions, nullptr);
  ASSERT_EQ(conditions->size(), 6u);

  // A branch's taken flag says whether the macro directive in it takes effect.
  struct Expected final {
    int32_t m_type;
    uint32_t m_line;
    bool m_taken;
    uint32_t m_macroLine;  // the one macro directive in the branch, 0 for none
  };
  const Expected expected[] = {
      {vpiPMCIfdef, 18, true, 19},                                 // `ifdef XXX: XXX is defined
      {vpiPMCElsif, 20, false, 21},                                // `elsif YYY: a previous branch was taken
      {vpiPMCEndif, 22, false, 0},  {vpiPMCIfndef, 24, true, 25},  // `ifndef YYY: YYY is not defined
      {vpiPMCElse, 26, false, 27},                                 // `else: the `ifndef branch was taken
      {vpiPMCEndif, 28, false, 0},
  };
  for (size_t i = 0; i < 6; ++i) {
    const hldb::PreprocMacroCondition *const condition = conditions->at(i);
    EXPECT_EQ(condition->getType(), expected[i].m_type) << "condition " << i;
    EXPECT_EQ(condition->getStartLine(), expected[i].m_line) << "condition " << i;
    EXPECT_EQ(condition->getTaken(), expected[i].m_taken) << "condition " << i;
    const hldb::PreprocMacroDefinitionCollection *const macros = condition->getPreprocMacroDefinitions();
    if (expected[i].m_macroLine == 0) {
      EXPECT_TRUE((macros == nullptr) || macros->empty()) << "condition " << i;
      continue;
    }
    ASSERT_NE(macros, nullptr) << "condition " << i;
    ASSERT_EQ(macros->size(), 1u) << "condition " << i;
    EXPECT_EQ(macros->at(0)->getStartLine(), expected[i].m_macroLine) << "condition " << i;
    EXPECT_EQ(macros->at(0)->getParent(), static_cast<const hldb::Any *>(m_design)) << "condition " << i;
  }
}

// ---------------------------------------------------------------------------
// Event 0: `define XXX 1  -- name="XXX", has body
// ---------------------------------------------------------------------------
TEST_F(CompilerDirectivesDefine, FirstEventIsDefineXXX) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 0);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(m->getName(), std::string_view("XXX"));
  EXPECT_NE(m->getTokens(), nullptr) << "`define has a body, so getTokens() should be non-null";
}

// ---------------------------------------------------------------------------
// Event 1: `undef XXX  -- name="XXX", no body
// ---------------------------------------------------------------------------
TEST_F(CompilerDirectivesDefine, SecondEventIsUndefXXX) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 1);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(m->getName(), std::string_view("XXX"));
  EXPECT_TRUE(m->getTokens() == nullptr || m->getTokens()->empty())
      << "`undef has no body, so getTokens() should be null or empty";
}

// ---------------------------------------------------------------------------
// Event 2: `define YYY 0  -- name="YYY", has body
// The `elsif and `else branches were skipped by the preprocessor, so only
// the taken `ifndef branch appears here.
// ---------------------------------------------------------------------------
TEST_F(CompilerDirectivesDefine, ThirdEventIsDefineYYY) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 2);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(m->getName(), std::string_view("YYY"));
  EXPECT_NE(m->getTokens(), nullptr) << "`define has a body, so getTokens() should be non-null";
}

// ---------------------------------------------------------------------------
// Event 3: `undefineall  -- empty name, no body
// ---------------------------------------------------------------------------
TEST_F(CompilerDirectivesDefine, FourthEventIsUndefineall) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 3);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(m->getName().empty()) << "`undefineall has no macro name, getName() should be empty";
  EXPECT_TRUE(m->getTokens() == nullptr || m->getTokens()->empty())
      << "`undefineall has no body, so getTokens() should be null or empty";
}

// ---------------------------------------------------------------------------
// 5. PreprocMacroDefinition arguments and tokens
// ---------------------------------------------------------------------------

// LRM 22.5.1: `define XXX 1 and `define YYY 0 are simple object-like macros
// with no argument list. getArguments() must return null for both.
TEST_F(CompilerDirectivesDefine, DefineXXXHasNoArguments) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 0);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(m->getArguments(), nullptr) << "`define XXX 1 has no argument list";
}

TEST_F(CompilerDirectivesDefine, DefineYYYHasNoArguments) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 2);
  ASSERT_NE(m, nullptr);
  EXPECT_EQ(m->getArguments(), nullptr) << "`define YYY 0 has no argument list";
}

// LRM 22.5.1: `define XXX 1 and `define YYY 0 have a replacement body.
// getTokens() must return a non-null collection.
TEST_F(CompilerDirectivesDefine, DefineXXXHasTokens) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 0);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getTokens(), nullptr) << "`define XXX 1 must have body tokens";
}

TEST_F(CompilerDirectivesDefine, DefineYYYHasTokens) {
  const hldb::PreprocMacroDefinition *const m = getMacro(m_design, 2);
  ASSERT_NE(m, nullptr);
  EXPECT_NE(m->getTokens(), nullptr) << "`define YYY 0 must have body tokens";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
