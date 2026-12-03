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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
