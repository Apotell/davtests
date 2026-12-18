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
// Arguments: pads.hlc
// Source: tests/Verilator/t_sv_cpu_code/pads.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PadsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pads.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PadsTest, ReportsCompUndefinedVariable) {
  // line 10: NUMPADS = $size( pinout )
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("pinout"), 10, 22), nullptr)
      << "pinout at line 10";
  // line 55: PADTYPE_GPIO:
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 55, 9), nullptr)
      << "PADTYPE_GPIO at line 55";
  // line 76: PADTYPE_VDD:
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_VDD"), 76, 9), nullptr)
      << "PADTYPE_VDD at line 76";
  // line 85: PADTYPE_GND:
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GND"), 85, 9), nullptr)
      << "PADTYPE_GND at line 85";
}

TEST_F(PadsTest, ReportsUnsupportedTypespec) {
  // line 18: pads_if.mp_pads padsif,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pads_if::mp_pads"), 18, 3), nullptr)
      << "pads_if::mp_pads at line 18";
  // line 50: localparam t_padtype p_type = pinout[i].padtype;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_padtype"), 50, 18), nullptr)
      << "t_padtype at line 50";
  // line 51: localparam t_pinid p_id = pinout[i].id;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_pinid"), 51, 18), nullptr)
      << "t_pinid at line 51";
  // line 56: pad_gpio #( .ID( i ) )
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pad_gpio"), 56, 11), nullptr)
      << "pad_gpio at line 56";
  // line 78: pad_vdd #( .ID( i ) )
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pad_vdd"), 78, 13), nullptr)
      << "pad_vdd at line 78";
  // line 87: pad_gnd #( .ID( i ) )
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pad_gnd"), 87, 13), nullptr)
      << "pad_gnd at line 87";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
