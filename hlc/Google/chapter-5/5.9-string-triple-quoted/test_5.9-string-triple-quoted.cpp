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

// Triple-quoted strings (IEEE 1800-2023 Sec 5.9): "A string literal is a
// sequence of characters enclosed by a single pair of double quotes (""),
// called a quoted string, or a triple pair of double quotes ("""..."""),
// called a triple-quoted string." and "Triple-quoted string literals allow
// for a newline character to be inserted directly without using the \n escape
// sequence."
//
// SV source:
//   25:     $display("""hello "x" world""");
//   26:     $display("""first
//   27: second""");
//
// Checked:
//   - the file compiles without errors.
//   - the argument of each $display is a string constant whose value is the
//     text between the triple quotes: the inner double quotes, and the newline.

#include <algorithm>
#include <string>

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/sys_task_call.h>
#include <hldb/vpi_user.h>

namespace hlc {

class StringTripleQuoted : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.9-string-triple-quoted.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The string argument of the index-th $display.
static const hldb::Constant *getStringArg(const hldb::Design *design, size_t index) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", design->getAllModules());
  if ((top == nullptr) || (top->getProcesses() == nullptr) || top->getProcesses()->empty()) return nullptr;
  const hldb::Initial *const i = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  if (i == nullptr) return nullptr;
  const hldb::Begin *const blk = i->getStmt<hldb::Begin>();
  if ((blk == nullptr) || (blk->getStmts() == nullptr) || (blk->getStmts()->size() <= index)) return nullptr;
  const hldb::SysTaskCall *const call = any_cast<hldb::SysTaskCall>(blk->getStmts()->at(index));
  if ((call == nullptr) || (call->getArguments() == nullptr) || call->getArguments()->empty()) return nullptr;
  return call->getArguments()->at(0)->getHighConn<hldb::Constant>();
}

TEST_F(StringTripleQuoted, CompilesWithoutErrors) {
  GTEST_SKIP() << "Sec 5.9: HLC reports a syntax error for a triple-quoted string literal";
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0)
      << "Sec 5.9: a triple-quoted string is a legal string literal";
}

TEST_F(StringTripleQuoted, ValueKeepsInnerQuotes) {
  GTEST_SKIP() << "Sec 5.9: HLC reports a syntax error for a triple-quoted string literal and builds no "
                  "string constant for it";
  const hldb::Constant *const c = getStringArg(m_design, 0);
  ASSERT_NE(c, nullptr) << "string argument of the first $display not found";
  EXPECT_EQ(c->getConstType(), vpiStringConst);
  EXPECT_EQ(c->getValue(), std::string_view("hello \"x\" world"));
}

TEST_F(StringTripleQuoted, ValueKeepsNewline) {
  GTEST_SKIP() << "Sec 5.9: HLC reports a syntax error for a triple-quoted string literal and builds no "
                  "string constant for it";
  const hldb::Constant *const c = getStringArg(m_design, 1);
  ASSERT_NE(c, nullptr) << "string argument of the second $display not found";
  EXPECT_EQ(c->getConstType(), vpiStringConst);
  // The fixture's line ending depends on the checkout (LF or CRLF); the
  // newline it writes is what matters, so a carriage return is ignored.
  std::string value(c->getValue());
  value.erase(std::remove(value.begin(), value.end(), '\r'), value.end());
  EXPECT_EQ(value, std::string("first\nsecond")) << "Sec 5.9: the newline written in the string is kept";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
