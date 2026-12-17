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
// Arguments: TNocBadType.hlc
// Source: tests/TNocBadType/dut.sv
//
// CompInterfaceInstanceWithoutParentheses: an instance needs a parenthesized port connection list, even an
// empty one: hierarchical_instance ::= name_of_instance ( [ list_of_port_connections ] ) (Sec 25.3, A.4.1.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TNocBadTypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "TNocBadType.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TNocBadTypeTest, ReportsCompInterfaceInstanceWithoutParentheses) {
  // line 8: tnoc_types types;
  EXPECT_NE(findEvent(EventType::CompInterfaceInstanceWithoutParentheses, std::string_view("types"), 8, 16), nullptr)
      << "types at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
