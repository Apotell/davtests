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

// Diagnostics of signed8.v (Icarus/ivltests/signed8): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Signed8Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "signed8.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A signed actual connected to an unsigned formal (or the reverse) is legal: the value is
// converted as in an assignment (IEEE 1800-2023 13.5, 23.3.3.8). HLC warns about each one.
TEST_F(Signed8Test, WarnsOnSignedUnsignedConnections) {
  // line 39: mult58s dut(a[4:0], b[7:0], p);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "p", 39, 29), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
