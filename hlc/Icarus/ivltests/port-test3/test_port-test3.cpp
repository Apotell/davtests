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

// Diagnostics of port-test3.v (Icarus/ivltests/port-test3): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class PortTest3Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "port-test3.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// An inout port shall be a net, not a variable (IEEE 1800-2023 23.2.2.3, 23.3.3).
// An input port shall not be assigned inside its module (IEEE 1800-2023 23.3.3).
TEST_F(PortTest3Test, ReportsPortDeclarationErrors) {
  // line 9: module CPU (data, address, rw, clock, reset);
  EXPECT_NE(findEvent(EventType::CompIllegalVariableOnInoutPort, 9, 13), nullptr);
  // line 21: rw <= 1'b1;
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, 21, 17), nullptr);
  // line 25: rw <= 1'b0;
  EXPECT_NE(findEvent(EventType::CompAssignmentToInputPort, 25, 17), nullptr);
  // line 35: CPU fm (address, data, rw, clock, reset);
  EXPECT_NE(findEvent(EventType::CompIllegalVariableOnInoutPort, 35, 17), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
