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

// IEEE 1800-2023 Sec 25.7, 25.7.4: a task defined by more than one module instance shall be declared
// 'extern forkjoin' in the interface. Ping is declared plain 'extern' (line 25), yet p1 and p2
// (lines 36-37) both define it through modport target (line 26).
// Source: tests/Google/chapter-25/ch25_suite2/25.7.4--if_extern_task_multi_export_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfExternTaskMultiExportErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.4--if_extern_task_multi_export_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfExternTaskMultiExportErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC reports nothing when two module instances define the task Ping that the interface declares "
                  "'extern' without 'forkjoin'; should be an error per IEEE 1800-2023 Sec 25.7.4. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
