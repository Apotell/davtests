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
// Arguments: issue_00699.hlc
// Source: tests/YosysTests/regression/issue_00699/top.v
// Source: tests/YosysTests/regression/issue_00699/testbench.v
//
// CompNoInferredClock: a concurrent assertion outside a procedure needs an explicit clock or a default
// clocking; it shall be an error if no clock can be inferred (Sec 16.14.6, 16.16).
// CompTooManyPortConnections: an ordered port connection list shall not have more entries than the
// instantiated module has ports (Sec 23.3.2.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00699Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00699.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00699Test, ReportsCompNoInferredClock) {
  // issue_00699/top.v:11: property1: assert property ( X != 4'd0 );
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, std::string_view("property1"), 11, 13), nullptr)
      << "property1 at issue_00699/top.v:11";
  // issue_00699/top.v:12: property2: assert property ( X > 4'd0 );
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, std::string_view("property2"), 12, 13), nullptr)
      << "property2 at issue_00699/top.v:12";
}

TEST_F(Issue00699Test, ReportsCompTooManyPortConnections) {
  // issue_00699/testbench.v:27: top uut (clk,i,b);
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 27, 17), nullptr)
      << "uut at issue_00699/testbench.v:27";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
