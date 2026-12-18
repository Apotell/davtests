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
// Arguments: t_interface_gen.hlc
// Source: tests/Verilator/t_interface_gen.v
//
// CompNoModportInGenerate: a modport_declaration is a non_port_interface_item, not an
// interface_or_generate_item, so it cannot appear in a generate block (Sec 25.5, A.1.6).
// CompUnknownInterfaceMember: a hierarchical reference through an interface instance shall name an item
// of the interface (Sec 25.3); ifc declares get_valuea and get_valueb, not get_value.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TInterfaceGenTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_interface_gen.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TInterfaceGenTest, ReportsCompNoModportInGenerate) {
  // line 77: modport out_modport (output valuea);
  EXPECT_NE(findEvent(EventType::CompNoModportInGenerate, 77, 15), nullptr) << "line 77";
  // line 82: modport out_modport (output valueb);
  EXPECT_NE(findEvent(EventType::CompNoModportInGenerate, 82, 15), nullptr) << "line 82";
}

TEST_F(TInterfaceGenTest, ReportsCompUnknownInterfaceMember) {
  // line 38: if (itopa.get_value() != 4) $stop;
  EXPECT_NE(findEvent(EventType::CompUnknownInterfaceMember, std::string_view("get_value"), 38, 7), nullptr)
      << "get_value at line 38";
  // line 39: if (itopb.get_value() != 5) $stop;
  EXPECT_NE(findEvent(EventType::CompUnknownInterfaceMember, std::string_view("get_value"), 39, 7), nullptr)
      << "get_value at line 39";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
