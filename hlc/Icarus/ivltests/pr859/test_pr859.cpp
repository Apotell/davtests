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

// Diagnostics of pr859.v (Icarus/ivltests/pr859): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Pr859Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pr859.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// An ANSI port shall not be redeclared in the module body (IEEE 1800-2023 23.2.2.2).
TEST_F(Pr859Test, ReportsPortDeclarationErrors) {
  // line 10: reg [15:0] probe_data;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "probe_data", 10, 15), nullptr);
  // line 11: wire [3:0] probe_sel;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "probe_sel", 11, 15), nullptr);
  // line 11: wire [3:0] probe_sel;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, 11, 15), nullptr);
  // line 10: reg [15:0] probe_data;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, 10, 15), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
