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
// Arguments: pads_if.hlc
// Source: tests/Verilator/t_sv_cpu_code/pads_if.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadsIfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pads_if.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadsIfTest, ReportsCompUndefinedVariable) {
  // line 16: NUMPADS = $size( pinout );
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("pinout"), 16, 22), nullptr)
      << "pinout at line 16";
  // line 76: bit [PINID_D7:PINID_A0] exists;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_D7"), 76, 8), nullptr)
      << "PINID_D7 at line 76";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A0"), 76, 17), nullptr)
      << "PINID_A0 at line 76";
  // line 79: exists = {(PINID_D7+1){1'b0}};
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_D7"), 79, 17), nullptr)
      << "PINID_D7 at line 79";
  // line 80: for ( int i = 1; i <= $size( pinout ); i++ )
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("pinout"), 80, 35), nullptr)
      << "pinout at line 80";
  // line 81: if ( PINID_D7 >= pinout[i].id )
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_D7"), 81, 13), nullptr)
      << "PINID_D7 at line 81";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
