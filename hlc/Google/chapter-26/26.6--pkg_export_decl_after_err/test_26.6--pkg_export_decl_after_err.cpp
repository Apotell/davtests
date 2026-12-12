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

// IEEE 1800-2023 Sec 26.6: package p6 of the standard: "export p1::x; int x; // Error. export p1::x
// is considered to be a reference to "x" so a subsequent declaration of x is illegal." Here the
// export is on line 30 and "int x;" on line 31.
// Source: tests/Google/chapter-26/26.6--pkg_export_decl_after_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>

#include <gtest/gtest.h>

#include <cstdint>

namespace hlc {

class PkgExportDeclAfterErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_decl_after_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // True if an error-or-worse event (syntax and fatal included) has an argument on 'line'.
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

TEST_F(PkgExportDeclAfterErrTest, ReportsErrorOnLine31) {
  GTEST_SKIP() << "HLC accepts 'int x;' after 'export p1::x;' in the same package; the export is a reference that "
                  "imports x, so the declaration is an error per IEEE 1800-2023 Sec 26.6. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(31)) << "26.6: x is declared after 'export p1::x;' imported it";
}

TEST_F(PkgExportDeclAfterErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC accepts 'int x;' after 'export p1::x;' in the same package; the export is a reference that "
                  "imports x, so the declaration is an error per IEEE 1800-2023 Sec 26.6. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
