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

// IEEE 1800-2023 Sec 34.3: an encryption envelope is opened by `pragma protect begin and closed by
// `pragma protect end, and a decryption envelope by begin_protected/end_protected. An end_protected
// with no open decryption envelope, and an envelope still open at the end of the file, are malformed.
// The begin/end pair on lines 20-22 and the author keyword on line 25 are legal. The second end on
// line 23 is not an error: Sec 34.5.2 uses end only to mark, in the cleartext input to encryption,
// where the region to encrypt ends ("DECRYPTION INPUT: none"), and no clause makes an end without a
// begin an error.
// Arguments: illegal_protect_pragma.hlc
//
// ProtectEnvelopesLegalTest (34--protect-envelopes-legal.hlc) covers the legal side of Clause 34: the
// protect pragma directives a compiler accepts (34.2, 34.3, 34.5).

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

// -------------------------------------------------------------------------------------------------
// Tests for 34--protect-envelopes-legal.sv: protect pragma directives a compiler accepts.
//
// Checked:
//   - The file compiles without errors: two encryption envelopes one after the other, each end
//     closing the most recent begin (34.2), and the Table 34-1 keywords with the value forms of their
//     syntax in 34.5 (encoding, author, author_info, comment, key_*, digest_*,
//     viewport, reset, and `pragma reset protect).
//   - 34.2: the envelope keywords may be written in the begin directive (line 21) or in directives
//     of their own before it (lines 24-26); each directive keeps its pragma expressions in order.
//   - 34.3: a compiler only decrypts decryption envelopes, so the text inside an encryption envelope
//     (wires a, b and c) is cleartext and part of the design.
//   - The keyword = string forms keep their keyword and their string value.
//
// NOT CHECKED: encryption, decryption, key selection, digests, licenses and the default values of
// absent keywords (34.4). They are the work of an encrypting or decrypting tool and leave nothing in
// the design a compiler builds from this source.

class ProtectEnvelopesLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "34--protect-envelopes-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The `pragma directive that starts on 'line'.
  static const hldb::PragmaDirective *getPragma(uint32_t line) {
    const hldb::SourceFile *const sf =
        hldb::findByName<hldb::SourceFile>("34--protect-envelopes-legal.sv", m_design->getSourceFiles());
    if ((sf == nullptr) || (sf->getDirectives() == nullptr)) return nullptr;
    for (const hldb::Directive *const d : *sf->getDirectives()) {
      if (const hldb::PragmaDirective *const p = any_cast<hldb::PragmaDirective>(d)) {
        if (p->getStartLine() == line) return p;
      }
    }
    return nullptr;
  }

  // Checks that the protect pragma on 'line' holds, in order, the given keywords: a bare keyword
  // (empty value) or a keyword = value pair (value is the string, or empty for a parenthesized list).
  static void expectProtect(uint32_t line, const std::vector<std::pair<std::string_view, std::string_view>> &words,
                            bool hasValue) {
    const hldb::PragmaDirective *const d = getPragma(line);
    ASSERT_NE(d, nullptr) << "line " << line;
    EXPECT_EQ(d->getName(), std::string_view("protect")) << "line " << line;
    ASSERT_NE(d->getExprs(), nullptr) << "line " << line;
    ASSERT_EQ(d->getExprs()->size(), words.size()) << "line " << line;
    for (size_t i = 0; i < words.size(); ++i) {
      const hldb::Any *const e = d->getExprs()->at(i);
      if (!hasValue && words[i].second.empty()) {
        const hldb::RefObj *const keyword = any_cast<hldb::RefObj>(e);
        ASSERT_NE(keyword, nullptr) << "line " << line << ": " << words[i].first;
        EXPECT_EQ(keyword->getName(), words[i].first) << "line " << line;
        continue;
      }
      const hldb::Assignment *const a = any_cast<hldb::Assignment>(e);
      ASSERT_NE(a, nullptr) << "line " << line << ": " << words[i].first;
      const hldb::RefObj *const keyword = any_cast<hldb::RefObj>(a->getLhs());
      ASSERT_NE(keyword, nullptr) << "line " << line << ": " << words[i].first;
      EXPECT_EQ(keyword->getName(), words[i].first) << "line " << line;
      ASSERT_NE(a->getRhs(), nullptr) << "line " << line << ": " << words[i].first;
      if (words[i].second.empty()) continue;
      const hldb::Constant *const value = any_cast<hldb::Constant>(a->getRhs());
      ASSERT_NE(value, nullptr) << "line " << line << ": " << words[i].first;
      EXPECT_EQ(value->getConstType(), vpiStringConst) << "line " << line << ": " << words[i].first;
      EXPECT_EQ(value->getValue(), words[i].second) << "line " << line << ": " << words[i].first;
    }
  }
};

TEST_F(ProtectEnvelopesLegalTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session, nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// 34.3: only decryption envelopes are transformed for compilation; wires a, b and c are inside
// encryption envelopes and stay in the design.
TEST_F(ProtectEnvelopesLegalTest, EncryptionEnvelopeTextIsSource) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  for (std::string_view name : {"a", "b", "c"}) {
    EXPECT_NE(hldb::findByName<hldb::Net>(name, top->getNets()), nullptr) << name;
  }
}

// 34.2: "Interpretation of protected envelopes shall not be altered based on whether the sequence of
// pragma expressions occurs in a single protect pragma directive or in a sequence of protect pragma
// directives."
TEST_F(ProtectEnvelopesLegalTest, EnvelopeKeywordsInTheBeginDirective) {
  expectProtect(21, {{"data_method", "x-caesar"}, {"data_keyname", "rot13"}, {"begin", ""}}, false);
  expectProtect(23, {{"end", ""}}, false);
}

TEST_F(ProtectEnvelopesLegalTest, EnvelopeKeywordsInDirectivesOfTheirOwn) {
  expectProtect(24, {{"data_method", "x-caesar"}}, false);
  expectProtect(25, {{"data_keyname", "rot13"}}, false);
  expectProtect(26, {{"begin", ""}}, false);
  expectProtect(28, {{"end", ""}}, false);
}

// 34.5.5, 34.5.6, 34.5.16-34.5.18, 34.5.21, 34.5.23-34.5.25, 34.5.30: keyword = <string>.
TEST_F(ProtectEnvelopesLegalTest, StringValuedKeywords) {
  expectProtect(30, {{"author", "IP author"}, {"author_info", "v1"}, {"comment", "not encrypted"}}, false);
  expectProtect(31, {{"key_keyowner", "owner"}, {"key_method", "rsa"}, {"key_keyname", "k1"}}, false);
  expectProtect(32,
                {{"digest_method", "sha1"},
                 {"digest_keyowner", "owner"},
                 {"digest_key_method", "des-cbc"},
                 {"digest_keyname", "d1"}},
                false);
}

// 34.5.9, 34.5.32: keyword = ( subkeyword = value, ... ).
TEST_F(ProtectEnvelopesLegalTest, ParenthesizedKeywordValues) {
  expectProtect(29, {{"encoding", ""}}, true);
  expectProtect(34, {{"viewport", ""}}, true);
}

// 34.5.31: the reset pragma expression is a synonym for a reset pragma directive that contains protect.
TEST_F(ProtectEnvelopesLegalTest, ResetForms) {
  expectProtect(37, {{"reset", ""}}, false);
  const hldb::PragmaDirective *const d = getPragma(38);
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getName(), std::string_view("reset"));
  ASSERT_NE(d->getExprs(), nullptr);
  ASSERT_EQ(d->getExprs()->size(), 1u);
  EXPECT_EQ(d->getExprs()->at(0)->getName(), std::string_view("protect"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
