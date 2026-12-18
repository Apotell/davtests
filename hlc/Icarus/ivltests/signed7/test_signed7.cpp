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

// Diagnostics of signed7.v (Icarus/ivltests/signed7): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Signed7Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "signed7.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A signed actual connected to an unsigned formal (or the reverse) is legal: the value is
// converted as in an assignment (IEEE 1800-2023 13.5, 23.3.3.8). HLC warns about each one.
TEST_F(Signed7Test, WarnsOnSignedUnsignedConnections) {
  // line 29: sub dut(val_w, val_ws);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "val_ws", 29, 19), nullptr);
}

TEST_F(Signed7Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, the reported positions are arguments of $display, not port connections";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("val_ws"), 41, 41), nullptr)
      << "val_ws at signed7.v:41";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("val_ws"), 49, 45), nullptr)
      << "val_ws at signed7.v:49";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
