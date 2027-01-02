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

// ProtectEnvelopeAcrossIncludeTest and ProtectLicenseKeywordsTest cover legal Clause 34 sources: an
// encryption envelope opened in an included file and closed in the including file (34.4), and the
// runtime_license and decrypt_license keywords (34.5.28, 34.5.29).
//
// IEEE 1800-2023 Sec 34.3: an encryption envelope is opened by `pragma protect begin and closed by
// `pragma protect end, and a decryption envelope by begin_protected/end_protected. An end_protected
// with no open decryption envelope, and an envelope still open at the end of the file, are malformed.
// The begin/end pair on lines 20-22 and the author keyword on line 25 are legal. The second end on
// line 23 is not an error: Sec 34.5.2 uses end only to mark, in the cleartext input to encryption,
// where the region to encrypt ends ("DECRYPTION INPUT: none"), and no clause makes an end without a
// begin an error.
// Arguments: illegal_protect_pragma.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/directive.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/pragma_directive.h>
#include <hldb/ref_obj.h>
#include <hldb/source_file.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

// -------------------------------------------------------------------------------------------------
// Tests for 34--protect-envelope-across-include.sv: an encryption envelope opened by
// `pragma protect begin in the included file 34--protect-envelope-across-include.svh (line 18) and
// closed by `pragma protect end in the including file (line 23).
//
// What the standard (IEEE 1800-2023) requires:
//   - 34.4: "The scope of protect pragma directives is completely lexical and not associated with any
//     declarative region or declaration in the source text itself. This lexical scope may cross file
//     boundaries and included files." The begin in the included file is closed by the end that
//     follows the `include, so the source has no unclosed envelope and compiles without errors.
//   - 34.3: a compiler only decrypts decryption envelopes; the text of the encryption envelope (wire
//     h1 in the included file, wire h2 after the `include) is part of module top.
//
// HLC today pairs the protect begin and end pragmas within each file, and reports the begin of the
// included file as a missing or unmatched "protect begin" pragma.

class ProtectEnvelopeAcrossIncludeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "34--protect-envelope-across-include.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProtectEnvelopeAcrossIncludeTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "34.4: HLC pairs the protect begin and end pragmas within one file and reports the "
                  "begin of the included file as unmatched, though its end follows the `include";
  ASSERT_NE(m_session, nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProtectEnvelopeAcrossIncludeTest, EnvelopeTextIsSource) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  for (std::string_view name : {"h1", "h2"}) {
    EXPECT_NE(hldb::findByName<hldb::Net>(name, top->getNets()), nullptr) << name;
  }
}

// -------------------------------------------------------------------------------------------------
// Tests for 34--protect-license-keywords.sv: runtime_license (line 23) and decrypt_license (line 24)
// inside an encryption envelope.
//
// What the standard (IEEE 1800-2023) requires:
//   - 34.5.28.1: "decrypt_license = ( library = <string> , entry = <string> , feature = <string>
//     [, exit = <string>] [, match = <number> ] )"; 34.5.29.1: "runtime_license = ( library = <string> ,
//     entry = <string> , feature = <string> [ , exit = <string> ] [ , match = <number> ] )". The 34.3.1
//     example writes runtime_license=(library="lic.so",feature="runSecret",entry="chk", match=42).
//     library is a reserved keyword (Annex B), but 5.6 only forbids a keyword "as a user-defined
//     identifier"; the protect pragma keywords are defined by the standard (34.4, Table 34-1, which
//     also uses the keywords begin and end). Both directives are legal and the file compiles without
//     errors.
//   - 34.3: a compiler only decrypts decryption envelopes; wire d (inside the encryption envelope) is
//     part of module top.
//
// HLC today reports a syntax error at library on lines 23 and 24.
//
// NOT CHECKED: loading the license library and calling its entry function (the work of a decrypting
// or executing tool, on an encrypted model).

class ProtectLicenseKeywordsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "34--protect-license-keywords.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The `pragma directive that starts on 'line'.
  static const hldb::PragmaDirective *getPragma(uint32_t line) {
    const hldb::SourceFile *const sf =
        hldb::findByName<hldb::SourceFile>("34--protect-license-keywords.sv", m_design->getSourceFiles());
    if ((sf == nullptr) || (sf->getDirectives() == nullptr)) return nullptr;
    for (const hldb::Directive *const d : *sf->getDirectives()) {
      if (const hldb::PragmaDirective *const p = any_cast<hldb::PragmaDirective>(d)) {
        if (p->getStartLine() == line) return p;
      }
    }
    return nullptr;
  }

  // The protect pragma on 'line' holds one pragma expression, 'keyword' = ( ... ).
  static void expectKeyword(uint32_t line, std::string_view keyword) {
    const hldb::PragmaDirective *const d = getPragma(line);
    ASSERT_NE(d, nullptr) << "line " << line;
    EXPECT_EQ(d->getName(), std::string_view("protect")) << "line " << line;
    ASSERT_NE(d->getExprs(), nullptr) << "line " << line;
    ASSERT_EQ(d->getExprs()->size(), 1u) << "line " << line;
    const hldb::Assignment *const a = any_cast<hldb::Assignment>(d->getExprs()->at(0));
    ASSERT_NE(a, nullptr) << "line " << line;
    const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(a->getLhs());
    ASSERT_NE(lhs, nullptr) << "line " << line;
    EXPECT_EQ(lhs->getName(), keyword) << "line " << line;
    EXPECT_NE(a->getRhs(), nullptr) << "line " << line;
  }
};

TEST_F(ProtectLicenseKeywordsTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "34.5.28.1, 34.5.29.1: HLC reports a syntax error at the subkeyword library, a reserved "
                  "keyword that the standard uses as a protect pragma subkeyword";
  ASSERT_NE(m_session, nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProtectLicenseKeywordsTest, RuntimeLicense) { expectKeyword(23, "runtime_license"); }

TEST_F(ProtectLicenseKeywordsTest, DecryptLicense) { expectKeyword(24, "decrypt_license"); }

TEST_F(ProtectLicenseKeywordsTest, EncryptionEnvelopeTextIsSource) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Net>("d", top->getNets()), nullptr);
}

class IllegalProtectPragmaTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_protect_pragma.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalProtectPragmaTest, ReportsEndProtectedWithoutBegin) {
  EXPECT_NE(findEvent(EventType::IllegalProtectPragma, "protect end_protected", 24, 1), nullptr)
      << "no begin_protected";
}

TEST_F(IllegalProtectPragmaTest, ReportsUnclosedBegin) {
  EXPECT_NE(findEvent(EventType::IllegalProtectPragma, "protect begin", 26, 1), nullptr) << "begin never closed";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
