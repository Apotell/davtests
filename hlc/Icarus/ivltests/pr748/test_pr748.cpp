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

// Diagnostics of pr748.v (Icarus/ivltests/pr748): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Pr748Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pr748.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A signed actual connected to an unsigned formal (or the reverse) is legal: the value is
// converted as in an assignment (IEEE 1800-2023 13.5, 23.3.3.8). HLC warns about each one.
TEST_F(Pr748Test, WarnsOnSignedUnsignedConnections) {
  // line 19: check_mult(1,u,u_pos_two,u,u_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 19, 44), nullptr);
  // line 22: check_mult(2,u,u_pos_two,s,s_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_pos_two", 22, 34), nullptr);
  // line 22: check_mult(2,u,u_pos_two,s,s_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 22, 44), nullptr);
  // line 26: check_mult(3,u,u_pos_two,s,s_neg_two,s_prod,6'sb001100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_neg_two", 26, 34), nullptr);
  // line 26: check_mult(3,u,u_pos_two,s,s_neg_two,s_prod,6'sb001100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 26, 44), nullptr);
  // line 31: check_mult(4,s,s_pos_two,u,u_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_pos_two", 31, 22), nullptr);
  // line 31: check_mult(4,s,s_pos_two,u,u_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 31, 44), nullptr);
  // line 34: check_mult(5,s,s_pos_two,s,s_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_pos_two", 34, 22), nullptr);
  // line 34: check_mult(5,s,s_pos_two,s,s_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_pos_two", 34, 34), nullptr);
  // line 34: check_mult(5,s,s_pos_two,s,s_pos_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 34, 44), nullptr);
  // line 37: check_mult(6,s,s_pos_two,s,s_neg_two,s_prod,6'sb111100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_pos_two", 37, 22), nullptr);
  // line 37: check_mult(6,s,s_pos_two,s,s_neg_two,s_prod,6'sb111100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_neg_two", 37, 34), nullptr);
  // line 37: check_mult(6,s,s_pos_two,s,s_neg_two,s_prod,6'sb111100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 37, 44), nullptr);
  // line 43: check_mult(7,s,s_neg_two,u,u_pos_two,s_prod,6'sb001100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_neg_two", 43, 22), nullptr);
  // line 43: check_mult(7,s,s_neg_two,u,u_pos_two,s_prod,6'sb001100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 43, 44), nullptr);
  // line 46: check_mult(8,s,s_neg_two,s,s_pos_two,s_prod,6'sb111100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_neg_two", 46, 22), nullptr);
  // line 46: check_mult(8,s,s_neg_two,s,s_pos_two,s_prod,6'sb111100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_pos_two", 46, 34), nullptr);
  // line 46: check_mult(8,s,s_neg_two,s,s_pos_two,s_prod,6'sb111100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 46, 44), nullptr);
  // line 49: check_mult(9,s,s_neg_two,s,s_neg_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_neg_two", 49, 22), nullptr);
  // line 49: check_mult(9,s,s_neg_two,s,s_neg_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_neg_two", 49, 34), nullptr);
  // line 49: check_mult(9,s,s_neg_two,s,s_neg_two,s_prod,6'sb000100);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, "s_prod", 49, 44), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
