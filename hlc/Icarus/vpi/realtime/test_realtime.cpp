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

// Diagnostics of realtime.v (Icarus/vpi/realtime): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class VpiRealtimeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "realtime.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// No system task or function of this name is defined in the compilation. It would be provided
// by a VPI application (IEEE 1800-2023 36.7, 38.36), and none is loaded, so each call is reported.
TEST_F(VpiRealtimeTest, ReportsUndefinedSystemTasks) {
  // line 8: $test(test);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, "test", 8, 2), nullptr);
  // line 11: $test(test);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, "test", 11, 2), nullptr);
  // line 20: $test(test2);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, "test", 20, 2), nullptr);
  // line 23: $test(test2);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, "test", 23, 2), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
