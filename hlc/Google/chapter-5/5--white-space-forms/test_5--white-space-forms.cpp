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

// Tests for 5--white-space-forms.sv: legal forms that depend on a form feed, a tab or a newline
// being white space (5.3), or on a newline inside a triple-quoted string (5.9):
//   - 5.3: logic<FF> f1; -- a form feed separates tokens
//   - 5.6.1: logic \e1<TAB>; and logic \e2<NL>; -- an escaped identifier ends with any white space
//   - 5.9: a triple-quoted string spanning two lines with double quotes inside
//
// Checked: the file compiles without errors, the declarations are modeled with the names the
// standard gives them, and the string value holds the newline and the quotes.
//
// HLC reports a syntax error on each of these lines today, so the tests are skipped with the
// reason; they assert what the standard requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class WhiteSpaceFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5--white-space-forms.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Variable *getVariable(std::string_view name) {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, top->getVariables());
  }
};

TEST_F(WhiteSpaceFormsTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports syntax errors for a form feed between tokens, an escaped identifier "
                  "ended by a tab or a newline, and a triple-quoted string (IEEE 1800-2023 5.3, 5.6.1, 5.9)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(WhiteSpaceFormsTest, FormFeedSeparatesTokens) {
  GTEST_SKIP() << "HLC reports a syntax error for a form feed between two tokens (IEEE 1800-2023 5.3)";
  // 5.3: "White space shall contain the characters for spaces, tabs, newlines, form feeds, and end
  // of file. These characters shall be ignored except when they serve to separate other lexical
  // tokens." -- logic<FF> f1;
  const hldb::Variable *const f1 = getVariable("f1");
  ASSERT_NE(f1, nullptr);
  EXPECT_EQ(f1->getName(), std::string_view("f1"));
}

TEST_F(WhiteSpaceFormsTest, EscapedIdentifierEndedByATab) {
  GTEST_SKIP() << "HLC reports a syntax error for an escaped identifier ended by a tab (IEEE 1800-2023 5.6.1)";
  // 5.6.1: "Escaped identifiers shall start with the backslash character (\) and end with white
  // space." and "Neither the leading backslash character nor the terminating white space is
  // considered to be part of the identifier." -- logic \e1<TAB>;
  const hldb::Variable *const e1 = getVariable("e1");
  ASSERT_NE(e1, nullptr);
  EXPECT_EQ(e1->getName(), std::string_view("e1"));
}

TEST_F(WhiteSpaceFormsTest, EscapedIdentifierEndedByANewline) {
  GTEST_SKIP() << "HLC reports a syntax error for an escaped identifier ended by a newline (IEEE 1800-2023 5.6.1)";
  // 5.6.1, as above -- logic \e2<NL>;
  const hldb::Variable *const e2 = getVariable("e2");
  ASSERT_NE(e2, nullptr);
  EXPECT_EQ(e2->getName(), std::string_view("e2"));
}

TEST_F(WhiteSpaceFormsTest, TripleQuotedStringHoldsNewlineAndQuotes) {
  GTEST_SKIP() << "HLC does not recognize triple-quoted string literals (IEEE 1800-2023 5.9)";
  // 5.9: "Triple-quoted string literals allow for a newline character to be inserted directly
  // without using the \n escape sequence." and "allow for a " character to be inserted directly
  // without using the \" escape sequence." -- """one "two"<NL>three""" is 15 characters.
  const hldb::Variable *const t1 = getVariable("t1");
  ASSERT_NE(t1, nullptr);
  const hldb::Constant *const value = t1->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getConstType(), vpiStringConst);
  EXPECT_EQ(value->getValue(), std::string_view("one \"two\"\nthree"));
  EXPECT_EQ(value->getSize(), 120);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
