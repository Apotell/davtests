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

// IEEE 1800-2023 Sec 25.7.4 / A.2.9: 'extern forkjoin' is followed by a task_prototype only
// (extern_tf_declaration ::= extern method_prototype ; | extern forkjoin task_prototype ;), and
// "multiple export of functions is not allowed". Line 25 applies it to a function prototype.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.4--if_forkjoin_function_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfForkjoinFunctionErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.4--if_forkjoin_function_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfForkjoinFunctionErrTest, ReportsSyntaxErrorAtFunction) {
  // Line 25: "  extern forkjoin function int Get();"
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 25), nullptr);
}

TEST_F(IfForkjoinFunctionErrTest, CompilerReportsASyntaxError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_syntaxes, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
