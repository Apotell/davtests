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
// Arguments: signed6.hlc
// Source: tests/Icarus/ivltests/signed6.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Signed6Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "signed6.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Signed6Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: $display(\"val_w=%d, val_ws=%d\", val_w, val_ws);";
  // line 31: $display("val_w=%d, val_ws=%d", val_w, val_ws);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("val_ws"), 31, 41), nullptr)
      << "val_ws at line 31";
}

TEST_F(Signed6Test, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"FAILED == val_ws is wrong: "
                  "%b\", val_ws);";
  // line 39: $display("FAILED == val_ws is wrong: %b", val_ws);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("val_ws"), 39, 45), nullptr)
      << "val_ws at line 39";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
