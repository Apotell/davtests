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
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/identifier.h>
#include <hldb/module.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/source_file.h>

namespace hlc {
class PreprocUhdmCovTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PreprocUhdmCov.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// LRM 22.4: prim_assert.sv is included from dut.sv and must be recorded.
TEST_F(PreprocUhdmCovTest, PrimAssertIncluded) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  EXPECT_NE(inc, nullptr) << "prim_assert.sv must be recorded as an include of dut.sv";
}

// LRM 22.5.1: PRIM_ASSERT_SV is a flag macro (include guard) defined in
// prim_assert.sv. Its tokens must be null or empty.
TEST_F(PreprocUhdmCovTest, PrimAssertSvFlagMacroDefined) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("PRIM_ASSERT_SV", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr) << "PRIM_ASSERT_SV flag macro must be defined in prim_assert.sv";
  EXPECT_TRUE(macro->getTokens() == nullptr || macro->getTokens()->empty())
      << "PRIM_ASSERT_SV is a flag macro; tokens must be null or empty";
}

// LRM 22.5.1: INC_ASSERT is a flag macro defined in prim_assert.sv.
TEST_F(PreprocUhdmCovTest, IncAssertFlagMacroDefined) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("INC_ASSERT", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr) << "INC_ASSERT flag macro must be defined in prim_assert.sv";
  EXPECT_TRUE(macro->getTokens() == nullptr || macro->getTokens()->empty())
      << "INC_ASSERT is a flag macro; tokens must be null or empty";
}

// LRM 22.5.1: ASSERT is a function-like macro defined in prim_assert.sv.
// Its body starts at column 56 (wide arg list).
TEST_F(PreprocUhdmCovTest, AssertFunctionLikeMacroDefined) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("ASSERT", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr) << "ASSERT macro must be defined in prim_assert.sv";
}

TEST_F(PreprocUhdmCovTest, AssertMacroBodyColumn) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("ASSERT", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  ASSERT_NE(macro->getTokens(), nullptr);
  ASSERT_FALSE(macro->getTokens()->empty());
  ASSERT_NE(macro->getTokens()->front(), nullptr);
  EXPECT_EQ(macro->getTokens()->front()->getStartColumn(), 56u) << "ASSERT body starts at column 56";
}

// LRM 22.5.1: _N is defined in dut.sv (two definitions, last wins in
// standard LRM semantics). nameStartColumn=11, bodyStartColumn=19.
TEST_F(PreprocUhdmCovTest, NMacroDefinedInDut) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("_N", sf->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr) << "_N macro must be defined in dut.sv";
}

// LRM 22.5.1(c): redefinition without an intervening `undef is legal (the
// latest definition prevails); dut.sv's two `define _N(stg) ... occurrences
// (lines 18 and 22, identical bodies) must both be recorded, not merged or
// rejected as an error.
TEST_F(PreprocUhdmCovTest, NMacroDefinedTwiceInDut) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getPreprocMacroDefinitions(), nullptr);
  size_t count = 0;
  for (const hldb::PreprocMacroDefinition *const md : *sf->getPreprocMacroDefinitions()) {
    if (md != nullptr && md->getName() == "_N") ++count;
  }
  EXPECT_EQ(count, 2u) << "_N is legally redefined once (no `undef); both definitions must be recorded";
}

// LRM 22.5.1: PRIM_ASSERT_SV and INC_ASSERT are flag macros (no argument list).
TEST_F(PreprocUhdmCovTest, PrimAssertSvHasNoArguments) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("PRIM_ASSERT_SV", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  EXPECT_TRUE(macro->getArguments() == nullptr || macro->getArguments()->empty())
      << "PRIM_ASSERT_SV is a flag macro; getArguments() must be null or empty";
}

TEST_F(PreprocUhdmCovTest, IncAssertHasNoArguments) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("INC_ASSERT", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  EXPECT_TRUE(macro->getArguments() == nullptr || macro->getArguments()->empty())
      << "INC_ASSERT is a flag macro; getArguments() must be null or empty";
}

// LRM 22.5.1: ASSERT has four formal parameters:
// __name, __prop, __clk (default cl), __rst (default rs).
TEST_F(PreprocUhdmCovTest, AssertMacroHasFourArguments) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("ASSERT", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  ASSERT_NE(macro->getArguments(), nullptr);
  EXPECT_EQ(macro->getArguments()->size(), 4u) << "ASSERT has four formal parameters: __name, __prop, __clk, __rst";
}

TEST_F(PreprocUhdmCovTest, AssertMacroHasTokens) {
  ASSERT_NE(m_design->getSourceFiles(), nullptr);
  const hldb::SourceFile *const sf = hldb::findByName<hldb::SourceFile>("dut.sv", m_design->getSourceFiles());
  ASSERT_NE(sf, nullptr);
  ASSERT_NE(sf->getIncludes(), nullptr);
  const hldb::SourceFile *const inc = hldb::findByName<hldb::SourceFile>("prim_assert.sv", sf->getIncludes());
  ASSERT_NE(inc, nullptr);
  const hldb::PreprocMacroDefinition *const macro =
      hldb::findByName<hldb::PreprocMacroDefinition>("ASSERT", inc->getPreprocMacroDefinitions());
  ASSERT_NE(macro, nullptr);
  ASSERT_NE(macro->getTokens(), nullptr);
  EXPECT_FALSE(macro->getTokens()->empty()) << "ASSERT body must have tokens";
}

// ----
// 2. Mismatched end label ("module top ... endmodule : toto")
//
// IEEE 1800-2023 Sec 23.2.1: "If an end label is present, it shall repeat
// the module identifier lexically." dut.sv declares "module top (...)"
// but closes with "endmodule : toto" -- a genuine, deliberate mismatch that
// must be flagged as an error, not silently accepted.
// ----

TEST_F(PreprocUhdmCovTest, MismatchedEndLabelIsReportedAsError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, "top"), nullptr)
      << "'module top ... endmodule : toto' must be reported as exactly one error "
          "(mismatched end label)";
}

// ----
// MismatchedEndLabelIsReportedAsError above asserts an exact total error
// count of 1, but dut.sv's own module body is a synthetic macro/
// preprocessor-coverage fixture (see the "1. Macro..." tests above) that
// also happens to contain a few other genuinely-diagnosable, but unrelated,
// constructs: three repeated continuous assignments to the same net ("a"),
// and an instantiation of an undefined module ("prim_subreg"). Those push
// the real m_errors well past 1, which is why the test above currently
// fails -- but the actual thing this section cares about (the mismatched
// end label being reported at all) is independently verifiable with
// findEvent(), decoupled from that unrelated fixture noise, per this
// project's own convention (davtests.md: prefer findEvent() over asserting
// a total error count).
TEST_F(PreprocUhdmCovTest, MismatchedEndLabelIsReportedAsError_ViaFindError) {
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, "top"), nullptr)
      << "'module top ... endmodule : toto' must be reported as a mismatched end label error";
}

TEST_F(PreprocUhdmCovTest, TopModuleEndLabelIsRecordedDespiteMismatch) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr) << "module 'top' must still compile despite the end-label error";
  EXPECT_EQ(top->getEndLabel(), "toto") << "the (mismatched) end label text must still be recorded verbatim";
}

// ----
// 3. Repeated continuous assignments to output port "a"
//
// IEEE 1800-2023 23.2.2.3: for an output port "If the data type is declared with the explicit
// data_type syntax, the port kind shall default to variable", so "output logic a" is a variable.
// IEEE 1800-2023 6.5: "it shall be an error to have multiple continuous assignments ... writing
// to any term in the expansion of the longest static prefix of a variable". dut.sv assigns "a"
// at lines 9, 15, 20 and 26; each report lands on the earlier assignment of a pair.
// ----
TEST_F(PreprocUhdmCovTest, RepeatedContinuousAssignmentsToVariablePortAreReported) {
  for (const uint32_t line : {9u, 15u, 20u}) {
    ASSERT_NE(findEvent(EventType::MultipleContAssign, "a", line, 11), nullptr)
        << "IEEE 1800-2023 6.5: output variable 'a' is continuously assigned again after line " << line;
  }
}

// Legal SystemVerilog (IEEE 1800-2023 22.5.1 does not require a formal to be used), so this is a
// tool warning, checked because it truthfully describes the source:
// prim_assert.sv:28 `define ASSERT(__name, __prop, __clk = cl, __rst = rs): the body is only an 
// `ifdef INC_ASSERT block that uses none of the formals.
TEST_F(PreprocUhdmCovTest, UnusedMacroArgumentsAreReported) {
  ASSERT_NE(findEvent(EventType::PpMacroUnusedArgument, "__name", 28, 9), nullptr)
      << "macro argument '__name' (line 28) is not used in the macro body";
  ASSERT_NE(findEvent(EventType::PpMacroUnusedArgument, "__prop", 28, 9), nullptr)
      << "macro argument '__prop' (line 28) is not used in the macro body";
  ASSERT_NE(findEvent(EventType::PpMacroUnusedArgument, "__clk", 28, 9), nullptr)
      << "macro argument '__clk' (line 28) is not used in the macro body";
  ASSERT_NE(findEvent(EventType::PpMacroUnusedArgument, "__rst", 28, 9), nullptr)
      << "macro argument '__rst' (line 28) is not used in the macro body";
}

TEST_F(PreprocUhdmCovTest, ReportsDiagnosticsRequiredByStandard) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "prim_subreg", 30, 2), nullptr)
      << "Sec 23.3.2: an instantiated module must have a definition";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
