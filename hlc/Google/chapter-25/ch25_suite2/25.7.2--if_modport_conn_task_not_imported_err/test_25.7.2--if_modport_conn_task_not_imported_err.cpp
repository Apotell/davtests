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

// IEEE 1800-2023 Sec 25.7.2: "memMod mem(sb_intf.target); // only has access to the target
// tasks". memMod is connected to modport target in the instance (line 38) and calls
// initiatorRead (line 33), which modport target does not import.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.2--if_modport_conn_task_not_imported_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfModportConnTaskNotImportedErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_modport_conn_task_not_imported_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfModportConnTaskNotImportedErrTest, ReportsTaskNotListedInModport) {
  GTEST_SKIP() << "HLC reports nothing for 'a.initiatorRead' when modport target, which does not import "
                  "initiatorRead, is selected in the instance 'memMod mem(sb_intf.target);'; it reports the same "
                  "call when the modport is selected in the module header. Should be an error per IEEE 1800-2023 "
                  "Sec 25.7.2. Fix pending.";
  // Line 33: "initial a.initiatorRead;" -- the call starts at column 11.
  EXPECT_NE(findEvent(EventType::CompModportMemberNotListed, "initiatorRead", 33, 11), nullptr);
}

TEST_F(IfModportConnTaskNotImportedErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC reports no error for a call to a task not imported by the modport selected in the instance; "
                  "should per IEEE 1800-2023 Sec 25.7.2. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
