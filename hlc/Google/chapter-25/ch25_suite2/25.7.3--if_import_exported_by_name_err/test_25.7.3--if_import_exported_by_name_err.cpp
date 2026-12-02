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

// IEEE 1800-2023 Sec 25.7 / 25.7.3: a modport can import by identifier only, except "when a
// modport is used to import a subroutine from another module ... a full prototype shall be used".
// Modport initiator imports Read by name (line 26), but Read is defined in memMod and exported
// through modport target.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.3--if_import_exported_by_name_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfImportExportedByNameErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.3--if_import_exported_by_name_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfImportExportedByNameErrTest, ReportsImportNeedsPrototype) {
  // Line 26: "modport initiator (import Read);" -- Read starts at column 29.
  EXPECT_NE(findEvent(EventType::CompModportImportNeedsPrototype, "Read", 26, 29), nullptr);
}

TEST_F(IfImportExportedByNameErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
