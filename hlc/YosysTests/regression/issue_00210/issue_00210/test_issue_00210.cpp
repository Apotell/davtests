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
// Arguments: issue_00210.hlc
// Source: tests/YosysTests/regression/issue_00210/testbench.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00210Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00210.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A signed actual connected to an unsigned port (or the reverse) is legal, the value being converted as
// in an assignment (IEEE 1800-2023 23.3.3.8); HLC warns about the signedness difference.
TEST_F(Issue00210Test, ReportsSignedUnsignedPortConn) {
  // line 21: top uut(a);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("a"), 21, 13), nullptr) << "a at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
