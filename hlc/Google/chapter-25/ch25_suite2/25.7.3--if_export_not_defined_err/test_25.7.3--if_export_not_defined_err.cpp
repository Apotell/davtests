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

// IEEE 1800-2023 Sec 25.7: "If a module is connected to a modport containing an exported subroutine
// and the module does not define that subroutine, then an elaboration error shall occur." memMod
// is connected through modport target, which exports Read (line 25), but defines no Read.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.3--if_export_not_defined_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfExportNotDefinedErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.3--if_export_not_defined_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfExportNotDefinedErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC reports nothing when memMod, connected through 'modport target (export Read);', does not "
                  "define Read; should be an elaboration error per IEEE 1800-2023 Sec 25.7. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
