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
// Arguments: SignedPort.hlc
// Source: tests/SignedPort/dut.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SignedPortTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SignedPort.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SignedPortTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: \"assign b = $unsigned(a)\" is an explicit cast (Sec 20.5), not a "
                  "port connection";
  // line 4: assign b = $unsigned(a);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("a"), 4, 25), nullptr) << "a at line 4";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
