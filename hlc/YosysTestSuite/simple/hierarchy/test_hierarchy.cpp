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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: hierarchy.hlc
// Source: tests/YosysTestSuite/simple/hierarchy.v
//
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class HierarchyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "hierarchy.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(HierarchyTest, ReportsSignedUnsignedPortConn) {
  // line 12: submod #(-3'sd1, -3'sd1) foo (a, b, y1, y2, y3, y4);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("b"), 12, 34), nullptr) << "b at line 12";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
