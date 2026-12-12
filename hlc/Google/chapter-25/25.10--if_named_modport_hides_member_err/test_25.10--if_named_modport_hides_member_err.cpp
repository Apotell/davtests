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

// IEEE 1800-2023 Sec 25.10: a modport restricts access through a port connection to the objects it
// lists. Line 31 'i.I = 0;' references I (line 25) through the named port 'ebus_i.mp i' (line 30);
// modport mp (line 27) does not list I.
// Source: tests/Google/chapter-25/25.10--if_named_modport_hides_member_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfNamedModportHidesMemberErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.10--if_named_modport_hides_member_err.hlc"}); }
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

// Line 31: "  initial i.I = 0;"
TEST_F(IfNamedModportHidesMemberErrTest, ErrorOnAccessLine) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(31));
}

TEST_F(IfNamedModportHidesMemberErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

// IEEE 1800-2023 Sec 25.10: through a modport only the listed members are accessible; I is not
// listed, so "i.I = 0" is reported on I.
TEST_F(IfNamedModportHidesMemberErrTest, MemberNotInModportIsReported) {
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "I", 31, 13), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
