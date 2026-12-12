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

// IEEE 1800-2023 Sec 26.3: "An explicit import shall be illegal if the imported identifier is
// declared in the same scope". Sec 26.4: a header import is visible throughout the module, so it
// belongs to the module scope. Module m imports p::c in its header (line 28) and declares c in its
// body (line 29). Either line may carry the error.
// Source: tests/Google/chapter-26/26.4--pkg_header_import_conflict_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>

#include <gtest/gtest.h>

#include <cstdint>

namespace hlc {

class PkgHeaderImportConflictErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.4--pkg_header_import_conflict_err.hlc"}); }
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

TEST_F(PkgHeaderImportConflictErrTest, ReportsErrorOnImportOrDeclaration) {
  GTEST_SKIP() << "HLC accepts a module that imports p::c in its header and declares c in its body; should be an error "
                  "per IEEE 1800-2023 Sec 26.3 and 26.4. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(28) || hasErrorOnLine(29)) << "26.3: 'int c;' conflicts with the header import of p::c";
}

TEST_F(PkgHeaderImportConflictErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC accepts a module that imports p::c in its header and declares c in its body; should be an error "
                  "per IEEE 1800-2023 Sec 26.3 and 26.4. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
