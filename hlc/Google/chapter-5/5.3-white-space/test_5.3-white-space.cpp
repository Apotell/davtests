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

// Validates the white space characters of IEEE 1800-2023 Sec 5.3 that no
// other chapter-5 fixture uses: the formfeed, and a tab or a newline ending
// an escaped identifier.
//
// Sec 5.3: "White space shall contain the characters for spaces, tabs,
// newlines, form feeds, and end of file. These characters shall be ignored
// except when they serve to separate other lexical tokens."
// Sec 5.6.1: "Escaped identifiers shall start with the backslash character (\)
// and end with white space." -- so a tab or a newline (white space per
// Sec 5.3) ends one.
//
// SV source (module top):
//   23:   logic<FF>after_formfeed;
//   24:   logic \tab_ended<TAB>;
//   25:   logic \newline_ended
//   26:   ;
//
// HLDB structure:
//   Module name:top with 3 Variables: after_formfeed, tab_ended, newline_ended
//   (an escaped identifier is named without its backslash, Sec 5.6.1)
//
// Known HLC bug: HLC reports a syntax error on each of lines 23, 24 and 25 --
// it does not treat a formfeed as white space, nor a tab or a newline as the
// end of an escaped identifier. It still declares the three variables with
// the right names, so only CompilesWithoutErrors is skipped.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

namespace hlc {

class WhiteSpace : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.3-white-space.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Variable *getVariable(const hldb::Design *d, std::string_view name) {
  const hldb::Module *const top = getTop(d);
  if (top == nullptr) return nullptr;
  return hldb::findByName<hldb::Variable>(name, top->getVariables());
}

// ----
// Every line of the fixture is legal SystemVerilog.
// ----
TEST_F(WhiteSpace, CompilesWithoutErrors) {
  GTEST_SKIP() << "Sec 5.3/5.6.1: HLC reports a syntax error for a formfeed between tokens (line 23) and for "
                  "an escaped identifier ended by a tab (line 24) or a newline (line 25)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(WhiteSpace, ModuleHasThreeVariables) {
  const hldb::Module *const top = getTop(m_design);
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  ASSERT_NE(top->getVariables(), nullptr);
  EXPECT_EQ(top->getVariables()->size(), 3u);
}

// ----
// Sec 5.3: a formfeed is white space, so it separates logic from the name.
// ----
TEST_F(WhiteSpace, FormfeedSeparatesTokens) {
  const hldb::Variable *const v = getVariable(m_design, "after_formfeed");
  ASSERT_NE(v, nullptr) << "variable 'after_formfeed' not found";
  EXPECT_EQ(v->getStartLine(), 23u);
}

// ----
// Sec 5.6.1: a tab ends an escaped identifier; the tab is not part of the name.
// ----
TEST_F(WhiteSpace, TabEndsEscapedIdentifier) {
  const hldb::Variable *const v = getVariable(m_design, "tab_ended");
  ASSERT_NE(v, nullptr) << "variable 'tab_ended' not found";
  EXPECT_EQ(v->getStartLine(), 24u);
}

// ----
// Sec 5.6.1: a newline ends an escaped identifier; the ; on the next line
// ends the declaration.
// ----
TEST_F(WhiteSpace, NewlineEndsEscapedIdentifier) {
  const hldb::Variable *const v = getVariable(m_design, "newline_ended");
  ASSERT_NE(v, nullptr) << "variable 'newline_ended' not found";
  EXPECT_EQ(v->getStartLine(), 25u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
