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
// Arguments: t_interface_modport_export.hlc
// Source: tests/Verilator/t_interface_modport_export.v
//
// CompModportImportNeedsPrototype: when a modport imports a subroutine from another module, a full
// prototype shall be used (Sec 25.7.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TInterfaceModportExportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_interface_modport_export.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TInterfaceModportExportTest, ReportsCompModportImportNeedsPrototype) {
  // line 24: import myfunc,
  EXPECT_NE(findEvent(EventType::CompModportImportNeedsPrototype, std::string_view("myfunc"), 24, 23), nullptr)
      << "myfunc at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
