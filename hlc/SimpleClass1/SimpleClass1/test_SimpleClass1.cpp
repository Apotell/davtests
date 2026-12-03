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

class SimpleClass1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleClass1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Class c2 is declared on line 96 and again on line 131 in the same scope; a name shall be
// declared once in a scope (IEEE 1800-2023 3.13).
TEST_F(SimpleClass1Test, ClassDefinedTwiceIsReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedClass, "c2", 131, 1), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
