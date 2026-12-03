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

// Diagnostics of pr498.v (Icarus/ivltests/pr498): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Pr498Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pr498.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The name is not declared in the scope (IEEE 1800-2023 6.10, 23.9).
// defparam foo names no parameter of the design (IEEE 1800-2023 23.10.1).
TEST_F(Pr498Test, ReportsUndefinedName) {
  // line 23: defparam foo = 3; /* This should generate a warning. */
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "foo", 23, 13), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
