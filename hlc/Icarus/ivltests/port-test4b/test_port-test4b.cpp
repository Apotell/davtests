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

// Diagnostics of port-test4b.v (Icarus/ivltests/port-test4b): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class PortTest4bTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "port-test4b.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A port shall have only one direction declaration (IEEE 1800-2023 23.2.2.1).
TEST_F(PortTest4bTest, ReportsPortDeclarationErrors) {
  // line 16: output b;
  EXPECT_NE(findEvent(EventType::CompMultiplyDeclaredPort, "b", 16, 8), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
