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

// IEEE 1800-2023 Sec 24.6: the items of an anonymous program are part of the program-wide space, and
// "identifiers declared inside an anonymous program cannot be referenced outside any program block".
// Line 33, "int x = p::f();", calls such a function from module top.
// Source: tests/Google/chapter-26/26.2--pkg_anonymous_program_from_module_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PkgAnonymousProgramFromModuleErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_anonymous_program_from_module_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PkgAnonymousProgramFromModuleErrTest, ReportsErrorOnLine33) {
  EXPECT_NE(findEvent(EventType::CompAnonymousProgramItemOutsideProgram, "f", 33, 11), nullptr)
      << "24.6: f of an anonymous program cannot be referenced from a module";
}

TEST_F(PkgAnonymousProgramFromModuleErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
