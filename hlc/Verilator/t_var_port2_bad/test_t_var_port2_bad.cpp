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
// Arguments: t_var_port2_bad.hlc
// Source: tests/Verilator/t_var_port2_bad.v
//
// CompUndeclaredPort: each port named in a non-ANSI port list shall also be declared in the module body
// as input, output, inout, ref or an interface port (Sec 23.2.2.1).
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarPort2BadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_port2_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarPort2BadTest, ReportsCompUndeclaredPort) {
  // line 6: module t (portwithoin);
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("portwithoin"), 6, 11), nullptr)
      << "portwithoin at line 6";
}

TEST_F(TVarPort2BadTest, ReportsCompPortDeclarationNotInPortList) {
  // line 7: input portwithin;
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("portwithin"), 7, 10), nullptr)
      << "portwithin at line 7";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
