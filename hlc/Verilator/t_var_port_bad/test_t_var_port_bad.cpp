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
// Arguments: t_var_port_bad.hlc
// Source: tests/Verilator/t_var_port_bad.v
//
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.
// CompUnknownPort: a named port connection shall name a port of the instantiated module (Sec 23.3.2.2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarPortBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_port_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarPortBadTest, ReportsCompPortDeclarationNotInPortList) {
  // line 15: input a, b;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("b"), 15, 13), nullptr)
      << "b at line 15";
}

TEST_F(TVarPortBadTest, ReportsCompUnknownPort) {
  // line 8: sub sub (.a(1'b1), .b(1'b0));
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("b"), 8, 24), nullptr) << "b at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
