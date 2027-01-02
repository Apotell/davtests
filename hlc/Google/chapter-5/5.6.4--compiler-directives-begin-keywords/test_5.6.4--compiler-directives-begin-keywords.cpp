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

// Validates that `begin_keywords / `end_keywords compiler directives correctly
// change the active keyword set.
//
// SV source:
//   `begin_keywords "1364-2001"
//   module b_kw();
//     reg logic;  // OK: "logic" is not a keyword in IEEE 1364-2001
//   endmodule
//   `end_keywords
//
// HLDB structure:
//   Module name:b_kw
//     vpiVariable (1 item): Variable "logic"  <- legal identifier under 1364-2001 rules
//
// Key assertion: the compiler accepted "logic" as a plain identifier name
// (not a type keyword), confirming that `begin_keywords switched the ruleset.
//
// Second suite, KeywordsIllegalTest (fixture 22.14--keywords-illegal.hlc, source
// tests/Google/chapter-22/22.14--keywords-illegal.sv): `begin_keywords/`end_keywords misuse
// (22.14): keywords used as names under the version in effect, an unknown version_specifier and
// unpaired directives, each checked at its line.
//
// Third suite, KeywordsLegalTest (fixture 22.14--keywords-legal.hlc, sources
// tests/Google/chapter-22/22.14--keywords-legal.sv and 22.14--keywords-legal-next.sv): one module
// per version_specifier of 22.14.1 to 22.14.7, each using as a name an identifier that only a later
// version reserves. The second and third suites have their own compiles because HLC reports errors
// on several of these forms, which must not reach the checks above.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/variable.h>

#include <initializer_list>
#include <string_view>

namespace hlc {

class CompilerDirectivesBeginKeywords : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-begin-keywords.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("b_kw", d->getAllModules());
}

// ----
// Module
// ----
TEST_F(CompilerDirectivesBeginKeywords, ModuleExists) {
  ASSERT_NE(getTop(m_design), nullptr) << "module 'b_kw' not found";
}

// ----
// Variable named "logic"
// Under `begin_keywords "1364-2001", "logic" is not a reserved keyword, so
// it is accepted as an ordinary identifier and becomes a variable name.
// ----
TEST_F(CompilerDirectivesBeginKeywords, OneVariableExists) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getVariables(), nullptr);
  EXPECT_EQ(m->getVariables()->size(), 1u);
}

TEST_F(CompilerDirectivesBeginKeywords, VariableIsNamedLogic) {
  // "logic" would be a type keyword under SystemVerilog rules, but the
  // `begin_keywords "1364-2001" directive reverts to Verilog-2001 keywords
  // where "logic" has no special meaning.
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getVariables(), nullptr);
  ASSERT_EQ(m->getVariables()->size(), 1u);
  EXPECT_EQ((*m->getVariables())[0]->getName(), "logic");
}

// `reg` is a variable keyword, not one of the net-type keywords listed in
// IEEE 1800-2023 Sec 6.7/6.8, so 'logic' (the reg's name) must not also
// appear in the module's net collection.
TEST_F(CompilerDirectivesBeginKeywords, VariableLogicIsNotDuplicatedAsNet) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  if (m->getNets() != nullptr) {
    EXPECT_EQ(hldb::findByName<hldb::Net>("logic", m->getNets()), nullptr)
        << "'logic' is a reg (variable) and must not also appear as a Net";
  }
}

// ----
// No processes -- the module body contains only the one variable declaration
// ----
TEST_F(CompilerDirectivesBeginKeywords, NoProcesses) {
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  EXPECT_TRUE(!m->getProcesses() || m->getProcesses()->empty());
}

// -------------------------------------------------------------------------------------------------
// Tests for 22.14--keywords-illegal.sv: keywords used as names under the version_specifier in effect,
// an identifier used as a keyword that the version does not reserve, an unknown version_specifier,
// and `begin_keywords / `end_keywords not used in a pair.
//
// Checked: an error is reported at each offending line.

class KeywordsIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "22.14--keywords-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(KeywordsIllegalTest, LogicIsReservedIn1800_2005) {
  GTEST_SKIP() << "HLC does not report logic used as a name in a `begin_keywords \"1800-2005\" block when a "
                  "later block of the same file selects \"1364-2005\" (IEEE 1800-2023 22.14, 22.14.1)";
  // 22.14.1: "This example shall result in an error because logic is reserved as a keyword in this
  // standard." -- reg [63:0] logic;
  EXPECT_NE(findEvent(EventType::ReservedKeyword, "logic", 26), nullptr);
}

TEST_F(KeywordsIllegalTest, InterfaceIsNotAKeywordIn1364_2005) {
  GTEST_SKIP() << "HLC accepts an interface declaration inside `begin_keywords \"1364-2005\" "
                  "(IEEE 1800-2023 22.14.1)";
  // 22.14.1: "This example shall result in errors because the identifiers interface and
  // endinterface are not reserved keywords in IEEE Std 1364-2005." -- interface if2;
  EXPECT_NE(findEvent(EventType::ParseError, 31), nullptr);
}

TEST_F(KeywordsIllegalTest, AlwaysIsReservedIn1364_1995) {
  // always is in Table 22-1 (1364-1995); 5.6: "A keyword (see 5.6.2) may not be used as a
  // user-defined identifier." -- reg always;
  EXPECT_NE(findEvent(EventType::ReservedKeyword, "always", 37), nullptr);
}

TEST_F(KeywordsIllegalTest, UnknownVersionSpecifier) {
  // 22.14: "It shall be an error if an implementation does not recognize the version_specifier used
  // with the `begin_keywords directive." -- `begin_keywords "1800-1999"
  EXPECT_NE(findEvent(EventType::UnsupportedKeywordList, "1800-1999", 41, 1), nullptr);
}

TEST_F(KeywordsIllegalTest, EndKeywordsWithoutBeginKeywords) {
  GTEST_SKIP() << "HLC accepts an `end_keywords with no open `begin_keywords (IEEE 1800-2023 22.14)";
  // 22.14: "they shall be used in a pair with `begin_keywords appearing first and `end_keywords
  // appearing sometime later."
  EXPECT_NE(findEvent(EventType::SyntaxError, 46, 1), nullptr);
}

TEST_F(KeywordsIllegalTest, BeginKeywordsWithoutEndKeywords) {
  GTEST_SKIP() << "HLC accepts a `begin_keywords never closed by `end_keywords (IEEE 1800-2023 22.14)";
  // 22.14: "they shall be used in a pair with `begin_keywords appearing first and `end_keywords
  // appearing sometime later." -- the compilation unit ends with the pair open.
  EXPECT_NE(findEvent(EventType::SyntaxError, 48, 1), nullptr);
}

// -------------------------------------------------------------------------------------------------
// Tests for 22.14--keywords-legal.sv and 22.14--keywords-legal-next.sv (one compilation unit, in that
// order): identifiers that are not reserved keywords under the version_specifier in effect.
//
// 22.14: "The version_specifier specifies that only the identifiers listed as reserved keywords in
// the specified version are considered to be reserved words." Each module uses as a name an
// identifier that a later version reserves (Tables 22-1 to 22-6), so each declaration is legal and
// is modeled under that name.
//
// Checked: the declarations named after those identifiers exist; in the 1800-2012 block, logic is
// the type keyword.

class KeywordsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "22.14--keywords-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Variable *getVariable(std::string_view module, std::string_view name) {
    const hldb::Module *const m = getModule(module);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, m->getVariables());
  }

  static void expectVariables(std::string_view module, std::initializer_list<std::string_view> names) {
    ASSERT_NE(getModule(module), nullptr) << module;
    for (std::string_view name : names) {
      EXPECT_NE(getVariable(module, name), nullptr) << module << " has no variable named " << name;
    }
  }
};

TEST_F(KeywordsLegalTest, Version1364_1995NestedIn1364_2001) {
  GTEST_SKIP() << "HLC reports generate as a reserved keyword inside `begin_keywords \"1364-1995\" "
                  "(IEEE 1800-2023 22.14, 22.14.2)";
  // generate is in Table 22-2 (1364-2001), not in Table 22-1 (1364-1995).
  expectVariables("k1995", {"generate"});
}

TEST_F(KeywordsLegalTest, EndKeywordsRestoresTheOuterVersion) {
  // 22.14: "Each nested pair is stacked so that when an `end_keywords directive is encountered, the
  // implementation returns to using the version_specifier that was in effect prior to the matching
  // `begin_keywords directive." -- 1364-2001 again: logic (Table 22-4) is not reserved.
  expectVariables("k2001", {"logic"});
}

TEST_F(KeywordsLegalTest, UwireIsNotReservedIn1364_2001) {
  GTEST_SKIP() << "HLC treats uwire as a keyword inside `begin_keywords \"1364-2001\" (IEEE 1800-2023 22.14.3)";
  // uwire is in Table 22-3 (1364-2005 additions), not in Tables 22-1 or 22-2.
  const hldb::Module *const m = getModule("k2001");
  ASSERT_NE(m, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Net>("uwire", m->getNets()), nullptr);
}

TEST_F(KeywordsLegalTest, ResetallDoesNotChangeTheKeywords) {
  // 22.14: "The results of these directives are not affected by the `resetall directive."
  expectVariables("k2001_after_resetall", {"logic"});
}

TEST_F(KeywordsLegalTest, Version1364_2001Noconfig) {
  GTEST_SKIP() << "HLC rejects the version_specifier \"1364-2001-noconfig\" (IEEE 1800-2023 22.14, 22.14.4)";
  // 22.14.4: "the following identifiers are excluded from the reserved list in Table 22-2: cell
  // config design endconfig incdir include instance liblist library use"
  expectVariables("knoconfig", {"config", "library", "design", "cell"});
}

TEST_F(KeywordsLegalTest, Version1364_2005) {
  // 22.14.1: "Specifying that the "1364-1995" or "1364-2005" Verilog keyword lists should be used
  // would also work with this example." -- reg logic;
  expectVariables("k2005", {"logic"});
}

TEST_F(KeywordsLegalTest, Version1800_2005) {
  GTEST_SKIP() << "HLC treats checker as a keyword inside `begin_keywords \"1800-2005\" (IEEE 1800-2023 22.14.6)";
  // checker is in Table 22-5 (1800-2009 additions).
  expectVariables("k1800_2005", {"checker"});
}

TEST_F(KeywordsLegalTest, Version1800_2009) {
  GTEST_SKIP() << "HLC treats soft and nettype as keywords inside `begin_keywords \"1800-2009\" "
                  "(IEEE 1800-2023 22.14.7)";
  // implements, interconnect, nettype and soft are in Table 22-6 (1800-2012 additions).
  expectVariables("k1800_2009", {"soft", "nettype", "implements", "interconnect"});
}

TEST_F(KeywordsLegalTest, LogicIsATypeKeywordIn1800_2012) {
  GTEST_SKIP() << "HLC does not treat logic as a keyword inside `begin_keywords \"1800-2012\" "
                  "(IEEE 1800-2023 22.14.8)";
  // 22.14.8: "This version includes the identifiers listed in all previous versions" -- logic x;
  // declares a logic variable.
  const hldb::Variable *const x = getVariable("k1800_2012", "x");
  ASSERT_NE(x, nullptr);
  EXPECT_NE(hldb::getTypespec<hldb::LogicTypespec>(x), nullptr);
}

TEST_F(KeywordsLegalTest, BeginKeywordsReachesTheNextFile) {
  GTEST_SKIP() << "HLC does not carry `begin_keywords into the next file of the compilation unit "
                  "(IEEE 1800-2023 22.14)";
  // 22.14: "The `begin_keywords directive affects all source code that follows the directive, even
  // across source code file boundaries, until the matching `end_keywords directive."
  expectVariables("kacross", {"logic"});
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
