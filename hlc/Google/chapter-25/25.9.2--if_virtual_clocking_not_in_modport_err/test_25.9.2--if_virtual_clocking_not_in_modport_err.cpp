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

// IEEE 1800-2023 Sec 25.9.2, 25.10: referencing a clocking block with dot notation through a virtual
// interface "only works for interfaces with no modports"; with a modport selected, only the objects
// that modport lists are accessible. Modport TB (line 29) does not list clocking sb, yet line 34
// 's.sb.req <= 1;' accesses it through 'virtual A_Bus.TB s' (line 33).
// Source: tests/Google/chapter-25/25.9.2--if_virtual_clocking_not_in_modport_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfVirtualClockingNotInModportErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9.2--if_virtual_clocking_not_in_modport_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // True if an event of error severity (or worse) is reported on 'line'.
  static bool hasErrorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if (loc.m_line == line) return true;
      }
    }
    return false;
  }
};

// Line 34: "    s.sb.req <= 1;"
TEST_F(IfVirtualClockingNotInModportErrTest, ErrorOnAccessLine) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(34));
}

TEST_F(IfVirtualClockingNotInModportErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

// IEEE 1800-2023 Sec 25.9.2, 25.10: the clocking block sb is not listed in the modport, so
// "s.sb.req <= 1" is reported on sb.
TEST_F(IfVirtualClockingNotInModportErrTest, ClockingNotInModportIsReported) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "sb", 34, 7), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
