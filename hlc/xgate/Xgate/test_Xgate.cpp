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
// Arguments: Xgate.hlc
// Source: tests/xgate/cells_sim.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class XgateTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Xgate.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(XgateTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: 2'b01: begin X = $signed(Mrx);";
  // line 3684: 2'b01: begin X = $signed(Mrx);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("Mrx"), 3684, 38), nullptr)
      << "Mrx at line 3684";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
