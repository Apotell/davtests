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

// Tests for 10--interconnect-decl-assignment-illegal.sv: an interconnect net with a net declaration
// assignment. The grammar has no such form (interconnect implicit_data_type [ # delay_value ]
// net_identifier ...), so it is a syntax error; it is kept in its own file so the error does not
// affect other cases.
//
// Checked: a syntax error is reported at the "=".

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class InterconnectDeclAssignmentIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "10--interconnect-decl-assignment-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(InterconnectDeclAssignmentIllegalTest, InterconnectNetWithANetDeclarationAssignment) {
  // 10.3.1: "An interconnect net (see 6.6.8) shall not have a net declaration assignment."
  // -- interconnect ic = a;
  EXPECT_NE(findEvent(EventType::ParseError, 25, 18), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
