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

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/identifier.h>
#include <hldb/module.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/source_file.h>

namespace hlc {
class UnitSimpleIncludeAndMacrosTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitSimpleIncludeAndMacros.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Same sources as SimpleIncludeAndMacros (see that test file for the full
// rationale): mode.vh's illegal macro invocations (missing/extra arguments,
// missing parentheses) and top.v's recursive BOTTOM/TOP/BOTTOM1 macro chain
// must be diagnosed per IEEE 1800-2023 Sec 22.5.1, and mode.vh's illegal
// top-level macro expansions produce bare statements outside any module.
TEST_F(UnitSimpleIncludeAndMacrosTest, CompilationHasExpectedMacroAndSyntaxErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::PpSyntaxError, 13, 17), nullptr) << "illegal top-level macro expansions in mode.vh must produce syntax errors";
  EXPECT_NE(findEvent(EventType::PpMacroParenthesisNeeded, 62, 1), nullptr);
  EXPECT_NE(findEvent(EventType::PpMacroNoDefaultValue, 36, 0), nullptr)
      << "illegal macro argument counts must be reported as errors";
  EXPECT_NE(findEvent(EventType::PpTooManyArgsMacro, 40, 0), nullptr)
      << "too many actual arguments for a macro must be reported as an error";
  // IEEE 1800-2023 22.5.1: "It shall be an error to specify more actual arguments than the number
  // of formal arguments." top_3.v:35 `MACRO1 ( 1 , , 3 , 4 ) passes 4 to 3 formals; top_3.v:45
  // `macro_with_args( out, in, toomany) passes 3 to 2.
  EXPECT_NE(findEvent(EventType::PpTooManyArgsMacro, "MACRO1", 35, 0), nullptr)
      << "`MACRO1 has 3 formal arguments and is called with 4";
  EXPECT_NE(findEvent(EventType::PpTooManyArgsMacro, "macro_with_args", 45, 0), nullptr)
      << "`macro_with_args has 2 formal arguments and is called with 3";
  // IEEE 1800-2023 22.5.1: "It shall be an error if any of the remaining formal arguments does not
  // have a default specified." mode.vh:38 `D() leaves y of D(x,y) without a value; mode.vh:49
  // `MACRO1 ( 1 ), top_3.v:37 `MACRO1 ( , ) and top_3.v:39 `MACRO1 ( ) leave c of
  // MACRO1(a=5,b="B",c) without one. top_3.v:41 `MACRO1 has no argument list at all, so c has no
  // value either (besides the missing parentheses, PpMacroParenthesisNeeded).
  EXPECT_NE(findEvent(EventType::PpMacroNoDefaultValue, "D", 38, 0), nullptr) << "`D() omits y, which has no default";
  EXPECT_NE(findEvent(EventType::PpMacroNoDefaultValue, "MACRO1", 49, 0), nullptr) << "`MACRO1 ( 1 ) omits c, which has no default";
  EXPECT_NE(findEvent(EventType::PpMacroNoDefaultValue, "MACRO1", 37, 0), nullptr) << "`MACRO1 ( , ) omits c, which has no default";
  EXPECT_NE(findEvent(EventType::PpMacroNoDefaultValue, "MACRO1", 39, 0), nullptr) << "`MACRO1 ( ) omits c, which has no default";
  EXPECT_NE(findEvent(EventType::PpMacroNoDefaultValue, "MACRO1", 41, 0), nullptr) << "`MACRO1 without parentheses gives c no value";
  // IEEE 1800-2023 22.5.1 (p.708): "For a macro with arguments, the parentheses are always required in
  // the macro call, even if all the arguments have defaults." top_3.v:41 is a bare `MACRO1.
  EXPECT_NE(findEvent(EventType::PpMacroParenthesisNeeded, "MACRO1", 41, 1), nullptr) << "`MACRO1 needs parentheses";
  // IEEE 1800-2023 22.5.1 (p.709): "The following is illegal syntax because it is split across a string:
  // `define first_half "start of string / $display(`first_half end of string");" -- top_2.v:43-45. The lone
  // quote before ");" on line 45 opens a string that the line never closes (5.9: "A quoted string shall be
  // contained in a single line").
  EXPECT_NE(findEvent(EventType::PpUnterminatedString, 45, 36), nullptr) << "top_2.v:45 split string";
  // IEEE 1800-2023 22.1/22.5.1: a grave accent starts either a compiler directive or the usage of
  // a defined text macro. top_3.v:16 `defaut_nettype (misspelled `default_nettype) is neither.
  EXPECT_NE(findEvent(EventType::PpUnkownMacro, "defaut_nettype", 16, 0), nullptr)
      << "`defaut_nettype is not a directive and no such macro is defined";
  EXPECT_NE(findEvent(EventType::PpRecursiveMacroDefinition, 47, 0), nullptr)
      << "the recursive BOTTOM/TOP/BOTTOM1 macro chain must be reported as an error";
}

// The .hlc passes "-y blah", and no directory "blah" exists next to the sources. -y is a tool
// option, not part of IEEE 1800, so the warning is checked against the command line only.
TEST_F(UnitSimpleIncludeAndMacrosTest, MissingLibraryPathIsReported) {
  const hlc::Event *const event = findEvent(EventType::CmdLibraryPathDoesNotExist);
  ASSERT_NE(event, nullptr);
  ASSERT_EQ(event->getArguments().size(), 1u);
  const hlc::EventArg *const arg = event->getArgument(0);
  ASSERT_NE(arg, nullptr);
  std::string_view value = arg->m_value;
  if (std::string_view::size_type pos = value.find('/'); pos != std::string_view::npos) {
    value = value.substr(pos + 1);
  }
  EXPECT_EQ(value, std::string_view("blah")) << "the -y library directory 'blah' does not exist";
}

// LRM 22.5.1: all FAKELIB_* modules from lib.v must compile (same sources
// as SimpleIncludeAndMacros, different .hlc driver).
TEST_F(UnitSimpleIncludeAndMacrosTest, FakelibNand2Compiles) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("FAKELIB_NAND2", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "FAKELIB_NAND2 must compile";
}

TEST_F(UnitSimpleIncludeAndMacrosTest, FakelibDffCompiles) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("FAKELIB_DFF", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "FAKELIB_DFF must compile";
}

// LRM 22.4: my_incl.vh must be recorded as an include of top.v.
TEST_F(UnitSimpleIncludeAndMacrosTest, MyInclVhIncluded) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("top.v", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("my_incl.vh", sf->getIncludes());
  EXPECT_NE(inc, nullptr) << "my_incl.vh must be recorded as an include of top.v";
}

// LRM 22.5.1: _my_incl_vh_ is the include guard defined in my_incl.vh.
TEST_F(UnitSimpleIncludeAndMacrosTest, MyInclVhGuardDefined) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("top.v", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("my_incl.vh", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("_my_incl_vh_", inc->getPreprocMacroDefinitions());
  EXPECT_NE(macro, nullptr) << "_my_incl_vh_ include guard must be defined in my_incl.vh";
}

// LRM 22.5.1: N is defined in top.v itself (object-like, body at col 11).
TEST_F(UnitSimpleIncludeAndMacrosTest, NMacroDefinedInTopV) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("top.v", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("N", sf->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr) << "N must be defined in top.v";
  ASSERT_NE(macro->getTokens(), nullptr);
  ASSERT_FALSE(macro->getTokens()->empty());
  ASSERT_NE(macro->getTokens()->front(), nullptr);
  EXPECT_EQ(macro->getTokens()->front()->getStartColumn(), 11u) << "N body starts at column 11";
}

// LRM 22.5.1: N is object-like (no argument list).
TEST_F(UnitSimpleIncludeAndMacrosTest, NMacroHasNoArguments) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("top.v", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("N", sf->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  EXPECT_TRUE(macro->getArguments() == nullptr || macro->getArguments()->empty())
      << "N is object-like; getArguments() must be null or empty";
}

TEST_F(UnitSimpleIncludeAndMacrosTest, NMacroHasOneToken) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("top.v", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("N", sf->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  ASSERT_NE(macro->getTokens(), nullptr);
  EXPECT_FALSE(macro->getTokens()->empty()) << "N body must have at least one token (4)";
}

// Legal SystemVerilog (IEEE 1800-2023 22.5.1 does not require a formal to be used), so this is a
// tool warning, checked because it truthfully describes the source:
// top_1.v:41 `define append(f) g``_master does not use f; top_1.v:43 `define DD(x,y,a,b) uses x, y 
// and a but not b.
TEST_F(UnitSimpleIncludeAndMacrosTest, UnusedMacroArgumentsAreReported) {
  ASSERT_NE(findEvent(EventType::PpMacroUnusedArgument, "f", 41, 9), nullptr)
      << "macro argument 'f' (line 41) is not used in the macro body";
  ASSERT_NE(findEvent(EventType::PpMacroUnusedArgument, "b", 43, 9), nullptr)
      << "macro argument 'b' (line 43) is not used in the macro body";
}

// IEEE 1800-2023 22.5.2: "An attempt to undefine a text macro that was not previously defined using a
// `define compiler directive can issue a warning." multipl (a typo of multiple) is never defined, and
// HLC warns at its `undef: 15:8 in top.v, top_1.v, top_2.v and top_4.v, 18:8 in top_3.v. The warning
// is HLC's choice.
TEST_F(UnitSimpleIncludeAndMacrosTest, UndefOfUnknownMacroIsReported) {
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, "multipl", 15, 8), nullptr) << "`undef multipl, line 15";
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, "multipl", 18, 8), nullptr) << "top_3.v: `undef multipl tt";
  EXPECT_EQ(findEvents(EventType::PpUndefUnkownMacro, 15, 8).size(), 4u) << "one per file at 15:8";
}

// Legal SystemVerilog: IEEE 1800-2023 5.9.1 says "An escaped character not appearing in Table 5-1 is
// treated the same as if the character was not escaped", so "Hum\pty" means "Humpty". It is still
// suspect (a likely typo), so HLC reports it as a warning: top_2.v:47 $display("Hum\pty ...").
TEST_F(UnitSimpleIncludeAndMacrosTest, UnknownEscapedSequenceIsReported) {
  ASSERT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, "\\p", 47, 15), nullptr)
      << "5.9.1: '\\p' is not in Table 5-1 and is reported as a warning";
}

// IEEE 1800-2023 22.7: "It shall be illegal for the `timescale directive to be specified within a design
// element." 22.3: the same for `resetall. `BLOB (mode.vh) expands to `timescale 10ns/10ps (N is defined, M1
// and M2 are not) inside module top of every top file; the event is at the invocation. top.v also has a
// `resetall before its endmodule. The 22:1 check matches top.v, top_1.v and top_2.v.
TEST_F(UnitSimpleIncludeAndMacrosTest, DirectivesInsideModuleAreReported) {
  EXPECT_NE(findEvent(EventType::PpIllegalDirectiveInDesignElement, "`timescale", 22, 1), nullptr)
      << "`BLOB in top.v, top_1.v, top_2.v";
  EXPECT_NE(findEvent(EventType::PpIllegalDirectiveInDesignElement, "`timescale", 25, 1), nullptr) << "`BLOB in top_3.v";
  EXPECT_NE(findEvent(EventType::PpIllegalDirectiveInDesignElement, "`timescale", 34, 1), nullptr) << "`BLOB in top_4.v";
  EXPECT_NE(findEvent(EventType::PpIllegalDirectiveInDesignElement, "`resetall", 39, 1), nullptr) << "top.v";
}

TEST_F(UnitSimpleIncludeAndMacrosTest, PastedNamesThatAreNotArgumentsAreReported) {
  // `` may join any two tokens (IEEE 1800-2023 22.5.1); HLC warns when a pasted name is not a formal argument.
  EXPECT_NE(findEvent(EventType::PpMacroUndefinedArgument, "g", 41, 9), nullptr)
      << "PpMacroUndefinedArgument for 'g' at 41:9 not found";
  EXPECT_NE(findEvent(EventType::PpMacroUndefinedArgument, "k", 43, 9), nullptr)
      << "PpMacroUndefinedArgument for 'k' at 43:9 not found";
  EXPECT_NE(findEvent(EventType::PpMacroUndefinedArgument, "z", 43, 9), nullptr)
      << "PpMacroUndefinedArgument for 'z' at 43:9 not found";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
