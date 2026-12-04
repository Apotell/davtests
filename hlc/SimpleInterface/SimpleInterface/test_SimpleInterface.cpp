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

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class SimpleInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleInterface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A modport is a non_port_interface_item, not an interface_or_generate_item (IEEE 1800-2023
// A.1.6), so 'modport tb (...)' inside the generate block on line 16 is illegal.
TEST_F(SimpleInterfaceTest, ModportInGenerateIsReported) {
  EXPECT_NE(findEvent(EventType::CompNoModportInGenerate, 16, 12), nullptr);
}

// Every name a modport lists shall be declared in its interface (IEEE 1800-2023 25.5):
// 'toto' and the clocking block 'cb' are not.
TEST_F(SimpleInterfaceTest, UndeclaredModportItemsAreReported) {
  EXPECT_NE(findEvent(EventType::CompModportUndefinedPort, "toto", 11, 41), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedClockingBlock, "cb", 16, 25), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "cb", 16, 25), nullptr);
}

// An ANSI port shall not be redeclared in the body (IEEE 1800-2023 23.2.2.2). In
// 'interface mem_if2 (input clk)' the body redeclares clk. In 'module toto (a, output b, c)' the
// list is ANSI (a defaults to inout, 23.2.2.3), so 'wire a,b,c' redeclares all three. In toto1 only
// b and c are ports; a is a new net.
TEST_F(SimpleInterfaceTest, RedeclaredAnsiPortsAreReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "clk", 6, 8), nullptr);
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "clk", 6, 8), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "a", 23, 10), nullptr);
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "a", 23, 10), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "b", 23, 12), nullptr);
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "b", 23, 12), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "c", 23, 14), nullptr);
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "c", 23, 14), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "b", 28, 12), nullptr);
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "b", 28, 12), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "c", 28, 14), nullptr);
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "c", 28, 14), nullptr);
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
