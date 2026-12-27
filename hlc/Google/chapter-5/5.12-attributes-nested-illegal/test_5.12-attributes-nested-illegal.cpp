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

// Nested attributes (IEEE 1800-2023 Sec 5.12): "Nesting of attribute
// instances is disallowed. It shall be illegal to specify the value of an
// attribute with a constant expression that contains an attribute instance."
//
// SV source:
//   23:   (* a = (* b *) 1 *) logic w;
//
// Checked:
//   - line 23 is a syntax error.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class AttributesNestedIllegal : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.12-attributes-nested-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AttributesNestedIllegal, NestedAttributeIsSyntaxError) {
  EXPECT_NE(findEvent(EventType::ParseError, 23), nullptr)
      << "Sec 5.12: an attribute value that contains an attribute instance must be a syntax error";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
