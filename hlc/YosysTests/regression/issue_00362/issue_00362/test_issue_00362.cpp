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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: issue_00362.hlc
// Source: tests/YosysTests/regression/issue_00362/testbench.v
//
// CompTooManyPortConnections: an ordered port connection list shall not have more entries than the
// instantiated module has ports (Sec 23.3.2.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00362Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00362.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00362Test, ReportsCompTooManyPortConnections) {
  // line 42: top uut (A,B,C,D,E,F,X,Y);
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 42, 15), nullptr)
      << "uut at line 42";
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 42, 17), nullptr)
      << "uut at line 42";
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 42, 19), nullptr)
      << "uut at line 42";
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 42, 21), nullptr)
      << "uut at line 42";
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 42, 23), nullptr)
      << "uut at line 42";
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 42, 25), nullptr)
      << "uut at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
