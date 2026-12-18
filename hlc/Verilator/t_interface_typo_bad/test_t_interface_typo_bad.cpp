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
// Arguments: t_interface_typo_bad.hlc
// Source: tests/Verilator/t_interface_typo_bad.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompIllegalInterfacePortConnection: an interface port shall be connected to an instance of the same
// interface (or a modport of it) (Sec 25.3, 25.5).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TInterfaceTypoBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_interface_typo_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TInterfaceTypoBadTest, ReportsUnsupportedTypespec) {
  // line 21: fo_intf the_foo;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fo_intf"), 21, 4), nullptr)
      << "fo_intf at line 21";
}

TEST_F(TInterfaceTypoBadTest, ReportsCompIllegalInterfacePortConnection) {
  // line 26: .foo (the_foo)
  EXPECT_NE(findEvent(EventType::CompIllegalInterfacePortConnection, std::string_view("the_foo"), 26, 15), nullptr)
      << "the_foo at line 26";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
