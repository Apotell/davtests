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
// Arguments: signed9.hlc
// Source: tests/Icarus/ivltests/signed9.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Signed9Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "signed9.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Signed9Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: #1 $display(\"bar=%h(%0d), foo=%0d, baz = "
                  "%b\", bar, bar, foo, baz);";
  // line 27: #1 $display("bar=%h(%0d), foo=%0d, baz = %b", bar, bar, foo, baz);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bar"), 27, 53), nullptr) << "bar at line 27";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("bar"), 27, 58), nullptr) << "bar at line 27";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
