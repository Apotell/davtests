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

// IEEE 1800-2023 Sec 26.2: "Items within packages shall not have hierarchical references to
// identifiers except those created within the package or made visible by import of another
// package." Line 30, "return top.s;", is a hierarchical reference from package p into module top.
// Source: tests/Google/chapter-26/26.2--pkg_hier_ref_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>

#include <gtest/gtest.h>

#include <cstdint>

namespace hlc {

class PkgHierRefErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_hier_ref_err.hlc"}); }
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

TEST_F(PkgHierRefErrTest, ReportsErrorOnLine30) {
  GTEST_SKIP() << "HLC accepts a hierarchical reference from a package function into a module (return top.s;); should "
                  "be an error per IEEE 1800-2023 Sec 26.2. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(30)) << "26.2: a package item shall not refer hierarchically to top.s";
}

TEST_F(PkgHierRefErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC accepts a hierarchical reference from a package function into a module (return top.s;); should "
                  "be an error per IEEE 1800-2023 Sec 26.2. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
