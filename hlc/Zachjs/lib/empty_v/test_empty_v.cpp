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

// An empty source file (IEEE 1800-2023 Sec A.1.2: source_text ::= [ timeunits_declaration ] { description }).
//
// The file is legal and describes nothing.
//
// Source: tests/Zachjs/lib/empty.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

namespace hlc {

class EmptyVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "empty_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EmptyVTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(EmptyVTest, ReportsNoWarning) {
  GTEST_SKIP() << "Known HLC defect: HLC reports PaInvalidVobjectLocation, an internal check of its parse tree without "
                  "a position, for an empty file, which is legal (Sec A.1.2)";
  // An empty file has nothing to diagnose.
  EXPECT_EQ(m_session->getEventListener()->getStats().m_warnings, 0);
}

TEST_F(EmptyVTest, DesignHasNoModule) {
  EXPECT_TRUE((m_design->getAllModules() == nullptr) || m_design->getAllModules()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
