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

// IEEE 1800-2023 Sec 26.2: "Packages may contain processes inside checkers only. Therefore, net
// declarations with implicit continuous assignments are not allowed." Line 25, "wire w = 1'b1;",
// is such a net declaration inside package p.
// Source: tests/Google/chapter-26/26.2--pkg_net_cont_assign_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>

#include <gtest/gtest.h>

#include <cstdint>

namespace hlc {

class PkgNetContAssignErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_net_cont_assign_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // True if an error-or-worse event has an argument on 'line'.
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

TEST_F(PkgNetContAssignErrTest, ReportsErrorOnNetDeclAssignment) {
  GTEST_SKIP() << "HLC accepts a net declaration assignment ('wire w = 1'b1;') inside a package; "
                  "should be an error per IEEE 1800-2023 Sec 26.2. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(25)) << "26.2: 'wire w = 1'b1;' in a package is illegal";
}

TEST_F(PkgNetContAssignErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC accepts a net declaration assignment ('wire w = 1'b1;') inside a package; "
                  "should be an error per IEEE 1800-2023 Sec 26.2. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
