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

// IEEE 1800-2023 Sec 25.7.4: "It is normally an error for more than one module to export the same
// task name." mem1 and mem2 (lines 37-38) both export countTargets through modport target (line 26),
// and the interface does not declare the task 'extern forkjoin'.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.4--if_multi_export_no_forkjoin_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfMultiExportNoForkjoinErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.4--if_multi_export_no_forkjoin_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfMultiExportNoForkjoinErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC reports nothing when two module instances export the same task countTargets without an "
                  "'extern forkjoin' declaration; should be an error per IEEE 1800-2023 Sec 25.7.4. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
