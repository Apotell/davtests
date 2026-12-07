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

// Diagnostics of contrib8.3.v (Icarus/ivltests/contrib8.3): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Contrib83Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "contrib8.3.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The instantiated module has no definition in the compilation (IEEE 1800-2023 23.3.2).
TEST_F(Contrib83Test, ReportsUndefinedModule) {
  // line 22: MUX_REG_8x8 PAGE_REG_B3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "MUX_REG_8x8", 22, 1), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
