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

// IEEE 1800-2023 Sec 25.8, A.2.1.2: interface_port_header ::= interface_identifier
// [ . modport_identifier ] | interface [ . modport_identifier ]. The port 'w_if #(16) b' (line 27)
// gives the interface port a parameter value assignment, which the header does not allow.
// Note: HLC reports this as "Illegal virtual interface use: b" although the source declares no virtual
// interface; the error should say that an interface port cannot take a parameter value assignment.
// Source: tests/Google/chapter-25/25.8--if_param_in_port_header_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfParamInPortHeaderErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_in_port_header_err.hlc"}); }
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

// Line 27: "module m (w_if #(16) b);"
TEST_F(IfParamInPortHeaderErrTest, ErrorOnPortHeaderLine) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(27));
}

TEST_F(IfParamInPortHeaderErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_errors + stats.m_syntaxes, 1);
}

// IEEE 1800-2023 Sec 25.8, A.2.1.2: an interface port header names the interface and an optional
// modport only. HLC reports "w_if #(16) b" as an illegal interface use on port b.
TEST_F(IfParamInPortHeaderErrTest, ParameterizedInterfacePortIsReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalVirtualInterface, "b", 27, 22), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
