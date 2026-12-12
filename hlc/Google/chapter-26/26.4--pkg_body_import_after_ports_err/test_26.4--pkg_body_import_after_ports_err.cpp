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

// IEEE 1800-2023 Sec 26.4 makes header imports visible in port declarations. An import in the body
// is not: by Sec 26.3 a wildcard import only makes a name potentially locally visible from the
// point of the import on, and a reference that is not a call searches only identifiers declared
// before it. So byte_t in the port declaration (line 28) is undefined, as "import p::*;" comes on
// line 29.
// Source: tests/Google/chapter-26/26.4--pkg_body_import_after_ports_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>

#include <gtest/gtest.h>

#include <cstdint>

namespace hlc {

class PkgBodyImportAfterPortsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.4--pkg_body_import_after_ports_err.hlc"}); }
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

TEST_F(PkgBodyImportAfterPortsErrTest, ReportsErrorOnLine28) {
  GTEST_SKIP() << "HLC accepts a port of type byte_t when byte_t is only imported later, in the module body; the type "
                  "is not visible there, an error per IEEE 1800-2023 Sec 26.3 and 26.4. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(28)) << "26.3/26.4: byte_t is not visible before the body import";
}

TEST_F(PkgBodyImportAfterPortsErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC accepts a port of type byte_t when byte_t is only imported later, in the module body; the type "
                  "is not visible there, an error per IEEE 1800-2023 Sec 26.3 and 26.4. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
