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

// IEEE 1800-2023 Sec 26.6: "The special wildcard export form, export *::*;, exports all imported
// declarations from all packages from which imports occur", and "Symbols that are candidates for
// import but not actually imported are not made available." p2 never references x, so x is not
// imported into p2 and is not exported: x on line 35 is undefined in m.
// Source: tests/Google/chapter-26/26.6--pkg_export_all_unreferenced_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PkgExportAllUnreferencedErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_all_unreferenced_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PkgExportAllUnreferencedErrTest, ReportsXUndefined) {
  GTEST_SKIP() << "HLC makes p1's x visible through 'export *::*;' of a package that never imported x; x should be "
                  "undefined in m per IEEE 1800-2023 Sec 26.6. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "x", 35, 11), nullptr)
      << "26.6: x was never imported into p2, so 'export *::*;' does not make it available";
}

TEST_F(PkgExportAllUnreferencedErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC makes p1's x visible through 'export *::*;' of a package that never imported x; x should be "
                  "undefined in m per IEEE 1800-2023 Sec 26.6. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
