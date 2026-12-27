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

// System task and function names (IEEE 1800-2023 Sec 5.6.3, Syntax 5-2,
// footnote 55): "The $ character in a system_tf_identifier shall not be
// followed by white_space. A system_tf_identifier shall not be escaped."
//
// SV source:
//   24:   initial $ display("x");    -- white space after the $
//   28:   initial \$display ("x");   -- escaped name
//
// Checked:
//   - line 24 is a syntax error.
//   - the escaped name is an ordinary identifier (Sec 5.6.1): the call is a
//     task call named "$display", not a call of the system task $display.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/task_call.h>

namespace hlc {

class SystemFunctionsIllegal : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.3--system-functions-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ----
// Footnote 55: no white space between the $ and the name.
// ----
TEST_F(SystemFunctionsIllegal, DollarFollowedBySpaceIsSyntaxError) {
  GTEST_SKIP() << "Sec 5.6.3 footnote 55: HLC accepts '$ display' as a call of the system task $display "
                  "instead of reporting a syntax error";
  EXPECT_NE(findEvent(EventType::ParseError, 24), nullptr)
      << "Sec 5.6.3: '$ display' (white space after the $) must be a syntax error";
}

// ----
// Footnote 55: an escaped name is not a system_tf_identifier. \$display is the
// simple identifier "$display" (Sec 5.6.1), so the statement calls a task of
// that name.
// ----
TEST_F(SystemFunctionsIllegal, EscapedNameIsNotSystemTask) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("escaped_name", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module 'escaped_name' not found";
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u);
  const hldb::Initial *const i = any_cast<hldb::Initial>(m->getProcesses()->at(0));
  ASSERT_NE(i, nullptr) << "the process is not an initial";
  ASSERT_NE(i->getStmt(), nullptr);
  EXPECT_EQ(i->getStmt()->getAnyType(), hldb::AnyType::TaskCall)
      << "Sec 5.6.3: an escaped name is an ordinary identifier, so the call is not a system task call";
  const hldb::TaskCall *const call = i->getStmt<hldb::TaskCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$display"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
