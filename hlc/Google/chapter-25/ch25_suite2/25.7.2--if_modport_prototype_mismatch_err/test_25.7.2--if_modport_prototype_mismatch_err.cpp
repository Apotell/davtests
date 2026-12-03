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

// IEEE 1800-2023 Sec 25.7: "The number and types of arguments in a prototype shall match the
// argument types in the subroutine declaration." The prototype imported by modport initiator
// (line 25) has two arguments; the task defined in the interface (line 26) has one.
// Source: tests/Google/chapter-25/ch25_suite2/25.7.2--if_modport_prototype_mismatch_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfModportPrototypeMismatchErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.2--if_modport_prototype_mismatch_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfModportPrototypeMismatchErrTest, ReportsPrototypeMismatch) {
  // Line 25: the prototype "task initiatorRead(...)" starts at column 29.
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "initiatorRead", 25, 29), nullptr);
}

TEST_F(IfModportPrototypeMismatchErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
