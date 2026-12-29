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

// Tests for 5--lexical-forms-legal.sv: legal lexical forms of Clause 5 that no other chapter 5
// test covers.
//
// Checked: the file compiles without errors, and each form is modeled as the standard reads it:
//   - 5.3: a tab separates tokens; a tab inside a string literal is part of its value
//   - 5.4: block comments do not nest; // means nothing inside a block comment, /* and */ nothing
//     inside a one-line comment (the declarations after them exist)
//   - 5.6: an identifier of 1024 characters is accepted ("the limit shall be at least 1024")
//   - 5.6.1/5.6.2: an escaped keyword is a user-defined identifier, named without the backslash
//   - 5.7.1: the size, base and digits of a based literal may each come from a macro
//   - 5.7.2: shortreal'(1.2) casts a real literal to shortreal
//   - 5.13: a built-in method call without arguments may leave out the empty parentheses

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/short_real_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string>
#include <string_view>

namespace hlc {

class LexicalFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5--lexical-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Variable *getVariable(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, top->getVariables());
  }
};

TEST_F(LexicalFormsLegalTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(LexicalFormsLegalTest, TabSeparatesTokens) {
  // 5.3: "White space shall contain the characters for spaces, tabs, ..." -- logic<TAB>t1;
  EXPECT_NE(getVariable("t1"), nullptr);
}

TEST_F(LexicalFormsLegalTest, TabIsSignificantInAString) {
  // 5.3: "blanks and tabs shall be considered significant characters in string literals" --
  // "a<TAB>b" is three characters.
  const hldb::Variable *const s1 = getVariable("s1");
  ASSERT_NE(s1, nullptr);
  const hldb::Constant *const value = s1->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getConstType(), vpiStringConst);
  EXPECT_EQ(value->getValue(), std::string_view("a\tb"));
  EXPECT_EQ(value->getSize(), 24);
}

TEST_F(LexicalFormsLegalTest, BlockCommentsDoNotNest) {
  // 5.4: "Block comments shall not be nested." -- /* outer /* inner */ ends at the first */.
  EXPECT_NE(getVariable("c1"), nullptr);
}

TEST_F(LexicalFormsLegalTest, OneLineCommentTokenHasNoMeaningInABlockComment) {
  // 5.4: "The one-line comment token // shall not have any special meaning inside a block comment"
  EXPECT_NE(getVariable("c2"), nullptr);
}

TEST_F(LexicalFormsLegalTest, BlockCommentTokensHaveNoMeaningInAOneLineComment) {
  // 5.4: "the block comment tokens /* and */ shall not have any special meaning inside a one-line
  // comment" -- the line after "// /*" is code.
  EXPECT_NE(getVariable("c3"), nullptr);
}

TEST_F(LexicalFormsLegalTest, IdentifierOf1024CharactersIsAccepted) {
  // 5.6: "Implementations may set a limit on the maximum length of identifiers, but the limit shall
  // be at least 1024 characters."
  const std::string name = "long_" + std::string(1019, 'x');
  ASSERT_EQ(name.size(), 1024u);
  EXPECT_NE(getVariable(name), nullptr);
}

TEST_F(LexicalFormsLegalTest, EscapedKeywordIsAUserDefinedIdentifier) {
  // 5.6.1: "An escaped keyword is treated as a user-defined identifier."; neither the backslash nor
  // the terminating white space is part of the identifier -- logic \module ;
  const hldb::Variable *const variable = getVariable("module");
  ASSERT_NE(variable, nullptr);
  EXPECT_EQ(variable->getName(), std::string_view("module"));
}

TEST_F(LexicalFormsLegalTest, BasedLiteralTokensFromMacros) {
  // 5.7.1: "It shall be legal to macro-substitute these three tokens." -- `LIT_SIZE `LIT_BASE ff
  // with LIT_SIZE = 8 and LIT_BASE = 'h is the 8-bit hexadecimal literal ff.
  const hldb::Variable *const m1 = getVariable("m1");
  ASSERT_NE(m1, nullptr);
  const hldb::Constant *const value = m1->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getConstType(), vpiHexConst);
  EXPECT_EQ(value->getSize(), 8);
  EXPECT_EQ(value->getValue(), std::string_view("ff"));
}

TEST_F(LexicalFormsLegalTest, RealLiteralCastToShortreal) {
  // 5.7.2: "A cast can be used to convert real literal values to the shortreal type (e.g.,
  // shortreal'(1.2))."
  const hldb::Variable *const sr = getVariable("sr");
  ASSERT_NE(sr, nullptr);
  const hldb::Operation *const cast = sr->getExpr<hldb::Operation>();
  ASSERT_NE(cast, nullptr);
  EXPECT_EQ(cast->getOpType(), vpiCastOp);
  ASSERT_NE(cast->getOperands(), nullptr);
  ASSERT_EQ(cast->getOperands()->size(), 2u);
  const hldb::RefTypespec *const type = any_cast<hldb::RefTypespec>(cast->getOperands()->at(0));
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getActual(), nullptr);
  EXPECT_EQ(type->getActual()->getAnyType(), hldb::AnyType::ShortRealTypespec);
  const hldb::Constant *const literal = any_cast<hldb::Constant>(cast->getOperands()->at(1));
  ASSERT_NE(literal, nullptr);
  EXPECT_EQ(literal->getConstType(), vpiRealConst);
  EXPECT_EQ(literal->getValue(), std::string_view("1.2"));
}

TEST_F(LexicalFormsLegalTest, MethodCallWithoutParentheses) {
  // 5.13: "When a subroutine built-in method call specifies no arguments, the empty parentheses, (),
  // following the subroutine name are optional." -- s2.len calls the built-in len of string.
  const hldb::Variable *const n1 = getVariable("n1");
  ASSERT_NE(n1, nullptr);
  const hldb::FuncCall *const call = n1->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("len"));
  ASSERT_NE(call->getTaskFunc(), nullptr);
  EXPECT_EQ(call->getTaskFunc()->getName(), std::string_view("len"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getActual(), getVariable("s2"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
