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

// IEEE 1800-2023 Sec 26.2, Syntax 26-1 footnote 3: "A timeunits_declaration shall be legal as a ...
// package_item only if it repeats and matches a previous timeunits_declaration within the same time
// scope." Line 27, "timeunit 1us;", does not match "timeunit 1ns;" on line 25.
// Source: tests/Google/chapter-26/26.2--pkg_timeunit_mismatch_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>

#include <gtest/gtest.h>

#include <cstdint>

namespace hlc {

class PkgTimeunitMismatchErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_timeunit_mismatch_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // True if an error-or-worse event (syntax and fatal included) has an argument on 'line'.
  static bool hasErrorOnLine(uint32_t line) {
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      for (const hldb::EventArg &arg : e.getArguments()) {
        if (arg.m_line == line) return true;
      }
    }
    return false;
  }
};

TEST_F(PkgTimeunitMismatchErrTest, ReportsErrorOnLine27) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(27)) << "26.2: 'timeunit 1us;' does not match the earlier 'timeunit 1ns;'";
}

TEST_F(PkgTimeunitMismatchErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

// IEEE 1800-2023 Sec 26.2: a second timeunit in package p shall repeat and match the first one;
// "timeunit 1us;" is reported.
TEST_F(PkgTimeunitMismatchErrTest, TimeunitMismatchIsReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalTimescale, "p", 27, 3), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
