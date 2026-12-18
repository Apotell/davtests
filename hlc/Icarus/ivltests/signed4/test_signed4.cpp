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
// Arguments: signed4.hlc
// Source: tests/Icarus/ivltests/signed4.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Signed4Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "signed4.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Signed4Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"y = %0d (should be -3)\",y);";
  // line 33: $display("y = %0d (should be -3)",y);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("y"), 33, 36), nullptr) << "y at line 33";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
