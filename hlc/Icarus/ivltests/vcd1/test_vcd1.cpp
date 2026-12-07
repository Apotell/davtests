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

// Diagnostics of vcd1.v (Icarus/ivltests/vcd1): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Vcd1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "vcd1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A port of a non-ANSI list shall be declared in the module body (IEEE 1800-2023 23.2.2.1).
TEST_F(Vcd1Test, ReportsPortDeclarationErrors) {
  // line 25: module xorckt (out,in0,in1);
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, "out", 25, 16), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
