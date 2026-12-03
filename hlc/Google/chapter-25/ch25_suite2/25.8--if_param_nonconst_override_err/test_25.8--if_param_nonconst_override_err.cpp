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

// IEEE 1800-2023 Sec 25.8, 23.10: interface parameters are overridden like module parameters, and a
// parameter value assignment shall be a constant expression. 'w_if #(n) u();' (line 30) uses the
// variable n (line 29).
// Note: HLC reports this as 'Undefined variable "n"' although n is declared on line 29; the error
// should say that the parameter value is not a constant expression.
// Source: tests/Google/chapter-25/ch25_suite2/25.8--if_param_nonconst_override_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfParamNonconstOverrideErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_nonconst_override_err.hlc"}); }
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

// Line 30: "  w_if #(n) u();"
TEST_F(IfParamNonconstOverrideErrTest, ErrorOnOverrideLine) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(30));
}

TEST_F(IfParamNonconstOverrideErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
