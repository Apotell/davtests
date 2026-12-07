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

// Diagnostics of escape3.v (Icarus/ivltests/escape3): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Escape3Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "escape3.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// "\c" is not an escape of Table 5-1, so it reads as "c" (IEEE 1800-2023 5.9.1). HLC warns.
TEST_F(Escape3Test, WarnsOnUnknownEscape) {
  // line 38: $display("FAILED -- top.\cpu3 !== cpu3");
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, 38, 28), nullptr);
  // line 48: $display("FAILED -- top.\cpu3 !== 1");
  EXPECT_NE(findEvent(EventType::PpUnrecognizedEscapedSequence, 48, 28), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
